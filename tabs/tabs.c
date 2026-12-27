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

  tabs_printf(handle, "single line with %% %d in it\n", 22);
  tabs_printf(handle, "oneline\ntwoline\nthird start: ");
  tabs_printf(handle, "tab_start\ttab_end\n");
  tabs_printf(handle, "pickup here then tab_start\ttab_end\n");

  tabs_printf(handle, "This is a wrap, without any special characters in it except for the last newline character here\n");
  tabs_printf(handle, "This is a wrap, caused by tabs\t\t\t\t\t\t\t\t\t\tend of the wrap");
  tabs_printf(handle, "\n\ndone\n");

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

 // just print22 it
 // hello--------hello+++++++--------hello
 // newline
 // hello thello thello------------------------n e w l i n enewlinehello--------hello--------hello------------------------n e w l i n e"

 // Lorem ipsum is a dummy or placeholder text commonly usedin graphic design, publishing, and web development. It is typically a corrupted version of De finibus bonorum et malorum");
 //
 // done");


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


// The ASCII characters that are used to denote a line ending 
// on various operating systems differ. A line ending, when
// related to a typewriter, is performed when the carriage is
// returned so the print head is located at the left margin.
// And the paper is advanced one line.  Hence, two distinct
// operations are performed.
//
// In the C programming language, a single character (an escape
// sequence) is used to denote a newline ('\n'). In effect, is 
// equivalent to two operations, as denoteded, by to ASCII
// characters, a carriage return (CR: '\13') and line feed 
// (LF:'\10'). It must also be noted, that '\n' character has 
// been to the LF ASCII code--which as caused much confusion.

// The table belows shows the combination of the ASCII 
// characters used to denote an end of line. 
//
//   Unix:        -lf   # Line Feed
//   Windows:     -crlf # Carriage Return followed by Line Feed
//   Classic Mac: -cr   # carriage Return
//

// In our implementation, we interpret the ASCII character of '\n'
// as -lfcr. I.e., the ASCII sequence of LF: ('\10') and then 
// CR ('\13').  This mirrors the actual mechanical process on a
// manual carriage. The roller is moves the page down one line, and
// THEN the carriage is set to the left margin.
//
// We, also, delay the setting the carriage to the left margin until
// the first character of the new line. This ensures that if the next
// line is NOT printed by `tab_printf`, no ill-effect is incurred.



#define print_carriage_return(ref) \
    print_spaces(file(ref), left_margin(ref)); \
    position(ref) = left_margin(ref);


#define print_string(ref, str)           \
        str[index]='\0';                 \
        fprintf(file(ref), "%s", str);   \
        str +=index;                     \
        index = 0;

#define print_line_feed(ref)             \
        fprintf(file(ref), "\n");        \
        position(ref) = 0;



extern void tabs_printf(tabs_t handle, char *format, ...) {
  i_tabs_t *ref = handle;

  char *buffer;    // a copy of `format` with directives applied
  char *str;       // The string within the `buffer` being processed
  int index;       // The current position within the `str`

  // Process the directives (%) in format
  {
     va_list ap;
     va_start(ap, format);
     vasprintf(&buffer, format, ap); 
     va_end(ap);
  }

  str = buffer;
  index = 0;

  // move_to_left_margin:
  if (position(ref) == 0 && left_margin(ref) != 0) {
    print_carriage_return(ref);
  }

  // Process one character at a time
  // updating position(), and index
  // position() will be within the body of the loop
  while (str[index] != '\0') {
    switch (str[index]) {
      case '\t':
        print_string(ref, str);

#define print_tab(ref)

        // now add the amount of space need
        int num_spaces;

        num_spaces = to_next_tab_stop(ref, position(ref));
        if (num_spaces > 0) {
          print_spaces(file(ref), num_spaces);
          position(ref) += num_spaces;
          str ++;

          last_bp(ref) = -1;
          break;
        }

        // if space <=0 this is effectively a newline
        // merge;

      case '\n':
        print_string(ref, str);
        print_line_feed(ref);
     
        // Optimization: Consume multiple '\n'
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
          char temp = str[index];
          str[index]='\0';
          fprintf(file(ref), "%s\n", str);
          str[index]=temp;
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

