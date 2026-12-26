#include <sys/uio.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/errno.h>
#include <stdbool.h>
#include <stdarg.h>
#include "tabs.h"

// ISSUE: if a sequence of \t-s occur at the wrap point
//   all of the \t-s (within the sequence) are consumed 
//   prior to the issuing the carriage return, i.e., the 
//   print of the \n. A \t that occurs after the wrap
//   point is retained.
//
// NOTE: that if a string is provided that is large
//   enough to require wrapping, would typically not
//   be using the tabbing facility.  HENCE, this 
//   issue should not be problematic.
//   


#define position(h)     h->position 
#define left_margin(h)  h->left_margin
#define file(h)         h->file
#define last_bp(h)      h->last_break_point
#define tabs_stops(h)   h->tabs_stops
#define right_margin(h) h->right_margin

#define MAX_TABS        (20)
#define DEFAULT_COLUMNS (80)

typedef struct {
  FILE *file;
  int  left_margin;
  int  tabs_stops[MAX_TABS];
  int  last_break_point;
  int  right_margin;
  int  position;
} i_tabs_t;


#define isEmptyString(s)  ((s != NULL) && (s[0] == '\0'))
static int isInteger(char * str, int * value_p);
static int to_next_tab_stop(i_tabs_t *ref, int position);
static void print_spaces(FILE *file, int count);
static char * skip_over_whitespace(char *str);      


int main(int argc, char *argv[]) {
  tabs_t handle;
  handle = tabs_fopen(stdout);

  tabs_printf(handle, "just print%d it", 22);
  tabs_printf(handle, "\n");
  tabs_printf(handle, "hello\thello%s\thello\nnewline", "+++++++");
  tabs_printf(handle, "\nhello thello thello\t\t\tn e w l i n e");
  tabs_printf(handle, "newlinehello\thello\thello\t\t\tn e w l i n e");
  tabs_printf(handle, "Lorem ipsum is a dummy or placeholder text commonly usedin graphic design, publishing, and web development. It is typically a corrupted version of De finibus bonorum et malorum");
  tabs_printf(handle, "\n\ndone\n");

  tabs_fopen(handle);

  return 0;
}

extern tabs_t tabs_fopen(FILE *file) {
  i_tabs_t *ref;

  ref = malloc(sizeof(i_tabs_t));
  tabs_reset( (tabs_t) ref);
  file(ref) = file;
  return (tabs_t) ref;
}

extern void tabs_reset(tabs_t handle) {
  i_tabs_t *ref = handle;

  position(ref)    = 0;
  left_margin(ref) = 0;
  // file(ref)     
  last_bp(ref) = -1;

  for (int i=0; i < MAX_TABS; i++)  
    tabs_stops(ref)[i] = 0;

  right_margin(ref) = DEFAULT_COLUMNS;
  char * temp = getenv("COLUMNS");
  if (temp != NULL) {
    isInteger(temp, &right_margin(ref));
  }
  return;
}

extern void tabs_set_left_margin(tabs_t handle, int left_margin) {
  i_tabs_t *ref = handle;

  left_margin(ref) = left_margin;
  return;
}

extern void tabs_set_right_margin(tabs_t handle, int width) {
  i_tabs_t *ref = handle;

  left_margin(ref) = width;
  return;
}  


extern void tabs_set_stops(tabs_t handle, int pos[]) {
  i_tabs_t *ref = handle;
  int last;

  last = 0;
  for (int i=0; i < MAX_TABS; i++) {
    tabs_stops(ref)[i] = pos[i];

    if (pos[i] == 0) break;

    if (pos[i] <= last) {
      fprintf(stderr, "tabs_set_stops: Tab-stop sequence in not accending.\n");
      tabs_stops(ref)[i] = last;
    }
    if (pos[i] > right_margin(ref)) {
      fprintf(stderr, "tabs_set_stops: Tab-stop value greater than right margin.\n");
      tabs_stops(ref)[i] = last;
    }
    last = pos[i];
  }
  return;
}

extern void tabs_set_stop_percent(tabs_t handle, int pos[]) {
  i_tabs_t *ref = handle;
  int length;
  int last;

  length = right_margin(ref) - left_margin(ref);

  last = 0;
  for (int i=0; i < MAX_TABS; i++) {
    tabs_stops(ref)[i] = (pos[i] / length);

    if (pos[i] == 0) break;

    if (pos[i] <= last) {
      fprintf(stderr, "tabs_set_stops: Tab-stop sequence in not accending.\n");
      tabs_stops(ref)[i] = last;
    }
    if (pos[i] > 100) {
      fprintf(stderr, "tabs_set_stops: Tab-stop value greater than right margin.\n");
      tabs_stops(ref)[i] = last;
    }
    last = pos[i];
  }
  return;
}

// Line endings on various operating systems differ. The table
// belows shows that a combination of the ASCII characters of
// carriage return (cr: '\13') and new line (nl:'\10').
//
//   Unix: -lf
//   Windows: -crlf
//   Classic Mac: -cr
//
// In our implementation, we interpret the ASCII character of '\n'
// as -lfcr. I.e., the ASCII sequence of nl: ('\10') and then 
// cr ('\13').  This mirrors the actual mechanical process on a
// manual carriage. The roller is moves the page down one line, and
// then the carriage is set to the left margin.
//
// More importantly, it sets the carriage to column 0, before a 
// new input line is processed, which can be associated with a
// subsequent call to tabs_printf. As part of the processing the
// next input line, the carriage is moved to the left margin.
extern void tabs_printf(tabs_t handle, char *format, ...) {
  i_tabs_t *ref = handle;

  char *buffer;    // a copy of `format` with directives applied
  char *str;       // The string within the `buffer` being processed
  int index;       // The current position within the `str`

//  int last_space;  // Used to determine where to break on a wrap

  // Process the directives (%) in format
  {
     va_list ap;
     va_start(ap, format);
     vasprintf(&buffer, format, ap); 
     va_end(ap);
  }

  str = buffer;
  index = 0;

  // move_to_left_margin: Carriage Return (but no linefeed.)
  if (position(ref) == 0) {
    print_spaces(file(ref), left_margin(ref));
    position(ref) = left_margin(ref);
  }

  // Process one character at a time
  // updating position(), and index
  // position() will be within the body of the loop
  while (str[index] != '\0') {
    switch (str[index]) {
      case '\t':
        str[index]='\0';
        fprintf(file(ref), "%s", str);
        str += index;
        index = 0;

        // now add the amount of space need
        int space;

        space = to_next_tab_stop(ref, position(ref));
        if (space > 0) {
          print_spaces(file(ref), space);
          position(ref) += space;
          str ++;

          last_bp(ref) = -1;
          break;
        }

        // if space <=0 this is effectively a newline
        // merge;

      case '\n': 
        str[index]='\0';
        fprintf(file(ref), "%s\n", str);
        str += index;
        index = 0;

        position(ref) = 0;
        while(str[1] == '\n') {
          fprintf(file(ref), "\n");
          str++;
        }

        // Are we done with the entire output
        //if (str[1] == '\0') return;

        if (str[1] != '\0') {
          print_spaces(file(ref), left_margin(ref));
          position(ref) = left_margin(ref);
        }

        str++;
        last_bp(ref) = -1; 

        break;

      case ' ':
        last_bp(ref) = index;
        // merge;

      default:
        if (position(ref) < right_margin(ref)) {
          position(ref) ++; index++;
          break;
        }

        // W R A P functionality
        if (last_bp(ref) == -1) {
          // The word is taking up the entire space
          // make the last_space to be the next char;
          last_bp(ref) = index + 1;        
        }

        { 
          char temp = str[last_bp(ref)];
          str[last_bp(ref)]='\0';
          fprintf(file(ref), "%s\n", str);
          str[last_bp(ref)]=temp;
        }
        str += last_bp(ref) -1;
        index = 0;

        print_spaces(file(ref), left_margin(ref));
        position(ref) = left_margin(ref);

        str ++;
        str = skip_over_whitespace(str);

        last_bp(ref) = -1;
        break;
    }
  }

  // Print out the residual string
  fprintf(file(ref), "%s", str);
  free(buffer);
  return;
}


extern void tabs_fclose(tabs_t handle){
  free((void *)handle);
}


// S T A T I C  F U N C T I O N S

static int to_next_tab_stop(i_tabs_t *ref, int position) {

  if (position + 8 > right_margin(ref)) return -1;


  return 8;
}

static void print_spaces(FILE *file, int count) {

 for(int i=0; i < count; i++) fprintf(file, "%c", '-');

}

static char * skip_over_whitespace(char *str) {      
  
  while (true) {
    switch (* str) {
      case ' ':
      case '\t':
        str++;
        continue;
    }
    return str;
  }
}



int isInteger(char * str, int * value_p) {
  char *endptr;
  int  value;

  value = strtol(str, &endptr, 0);
  if (isEmptyString(str)) return false;
  if (endptr[0] != '\0')  return false;

  if (value_p != NULL) (*value_p) = value;

  return true;
}

