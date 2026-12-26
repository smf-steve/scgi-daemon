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

// T E M P
int indent = 10;
int c_pos = 0;   // the current position
int width = 60;
int tabs[] = { 10, 20, 30};
// 


#define position(h)     h->position 
#define left_margin(h)  h->left_margin
#define file(h)         h->file
#define tabs_stops(h)   h->tabs_stops
#define right_margin(h) h->right_margin


typedef struct tabs_struct_t {
  int  position;         // the current position
  FILE *file;
  int  left_margin;
  int  tabs_stops[MAX_TABS];   // implicitly, the last tab is width
  int  right_margin;
} i_tabs_t;


#define isEmptyString(s)  ((s != NULL) && (s[0] == '\0'))
static int isInteger(char * str, int * value_p);
static int to_next_tab_stop(int c_pos);
static void print_spaces(FILE *file, int count);
static char * skip_over_whitespace(char *ptr);      


int main(int argc, char *argv[]) {
  tab_printf(stdout, "just print%d it", 22);
  tab_printf(stdout, "\n");
  tab_printf(stdout, "hello\thello%s\thello\nnewline", "+++++++");
  tab_printf(stdout, "\nhello thello thello\t\t\tn e w l i n e");
  tab_printf(stdout, "newlinehello\thello\thello\t\t\tn e w l i n e");
  tab_printf(stdout, "Lorem ipsum is a dummy or placeholder text commonly usedin graphic design, publishing, and web development. It is typically a corrupted version of De finibus bonorum et malorum");
  tab_printf(stdout, "\n\ndone\n");
  return 0;
}

extern tabs_t tabs_open(FILE *file) {
  i_tabs_t *ref;
  ref = malloc(sizeof(i_tabs_t));
  tabs_reset( (tabs_t) ref);
  return (tabs_t) ref;
}

extern void tabs_reset(tabs_t handle) {
  i_tabs_t *ref = handle;

  position(ref)    = 0;
  left_margin(ref) = 0;
  // file(ref)      
  for (int i=0; i < MAX_TABS; i++)  tabs_stops(ref)[i] = 0;
  right_margin(ref) = isInteger(getenv("COLUMNS"), &right_margin(ref));
  return;
}

extern void tabs_set_left_margin(tabs_t handle, int indent) {
  i_tabs_t *ref = handle;

  left_margin(ref) = indent;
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


//extern void tab_printf(tabs_t handle, char *format, ...);
void tab_printf(FILE * file, char *format, ...);


extern void tabs_close(tabs_t handle){
  free((void *)handle);
}







void tab_printf(FILE * file, char *format, ...) {
  // the format string is placed, in total, 
  // onto the `file` buffer.

  extern int c_pos;  // The current postion on the screen

  char *buffer;      // a copy of `format` with directives filled
  char *ptr;         // The relative start of `buffer`
  int index;         // The current (relative) position in the `buffer`
  int last_space;    // Used to determine where to break on a wrap

  // Process the directives (%) in format
  {
     va_list ap;
     va_start(ap, format);
     vasprintf(&buffer, format, ap); 
     va_end(ap);
  }

  ptr = buffer;
  last_space = -1;
  index = 0;

  // Perform the initial indentation
  if (c_pos == 0) {
    print_spaces(file, indent);
    c_pos = indent;
  }

  // Process one character at a time
  // updating c_post, and index
  // c_post will be within the body of the loop
  while (ptr[index] != '\0') {
    switch (ptr[index]) {
      case '\t':
        ptr[index]='\0';
        fprintf(file, "%s", ptr);
        ptr += index;
        index = 0;

        // now add the amount of space need
        int space;

        space = to_next_tab_stop(c_pos);
        if (space > 0) {
          print_spaces(file, space);
          c_pos += space;
          ptr ++;

          last_space = -1;
          break;
        }

        // if space <=0 this is effectively a newline
        // merge;

      case '\n': 
        ptr[index]='\0';
        fprintf(file, "%s\n", ptr);
        ptr += index;
        index = 0;

        c_pos = 0;
        while(ptr[1] == '\n') {
          fprintf(file, "\n");
          ptr++;
        }

        if (ptr[1] != '\0') {
          print_spaces(file, indent);
          c_pos = indent;
        }

        ptr++;
        last_space = -1; 

        break;

      case ' ':
        last_space = index;
        // merge;

      default:
        if (c_pos < width) {
          c_pos ++; index++;
          break;
        }

        // W R A P functionality
        if (last_space == -1) {
          // The word is taking up the entire space
          // make the last_space to be the next char;
          last_space = index + 1;        
        }

        { 
          char temp = ptr[last_space];
          ptr[last_space]='\0';
          fprintf(file, "%s\n", ptr);
          ptr[last_space]=temp;
        }
        ptr += last_space -1;
        index = 0;

        print_spaces(file, indent);
        c_pos = indent;

        ptr ++;
        ptr = skip_over_whitespace(ptr);

        last_space = -1;
        break;
    }
  }

  // Print out the residual string
  fprintf(file, "%s", ptr);
  free(buffer);
  return;
}



static int to_next_tab_stop(int c_pos) {
  extern int width;

  if (c_pos + 8 > width) return -1;
  return 8;
}

static void print_spaces(FILE *file, int count) {
 for(int i=0; i < count-1; i++) fprintf(file, "%c", '-');
 fprintf(file, "*");
}

static char * skip_over_whitespace(char *ptr) {      
  
  while (true) {
    switch (* ptr) {
      case ' ':
      case '\t':
        ptr++;
        continue;
    }
    return ptr;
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

