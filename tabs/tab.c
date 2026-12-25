#include <sys/types.h>
#include <sys/uio.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/errno.h>
#include <stdbool.h>

#include <stdarg.h>

void tab_printf(FILE * file, char *format, ...) {

int indent = 4;
int c_pos = 0;   // the current position
int width = 50;
int tabs[] = {8, 12, 14, 30, 50};   // implicitly, the last tab is width




static int to_next_tab_stop(int c_pos);
static void print_spaces(FILE *file, int count);
static char * skip_over_whitespace(char *ptr);      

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
