#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/errno.h>
#include <stdbool.h>
#include <stdarg.h>
#include <sys/uio.h>
#include <limits.h>
#include <assert.h>
#include <ctype.h>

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

#define left_margin(h)  h->left_margin
#define file(h)         h->file
#define tab_stops(h)    h->tab_stops
#define right_margin(h) h->right_margin
#define position(h)     h->position


#define MAX_TABS        (20)
#define COLUMN_MAX      (80)    // DEFAULT
#define COLUMN_ONE      (1)

typedef struct {
  FILE *file;
  // Note all values all 1-relative
  int  left_margin;
  int  tab_stops[MAX_TABS];
  int  right_margin;
  int  position;
} i_tabs_t;


#define isEmptyString(s)  ((s != NULL) && (s[0] == '\0'))

static int   isInteger(char * str, int * value_p);
static int   tab_location(i_tabs_t *ref, int tab_count);
static void  print_spaces(i_tabs_t *ref, int count);
static char  *consume_extra_whitespace(char *str);    

int main(int argc, char *argv[]) {
  tabs_t handle;
  handle = tabs_fopen(stdout);
  tabs_set_left_margin(handle, 4);
  // next shows issue with: COLUMNS=50  ./a.out
  //tabs_printf(handle, "initial \t\t\t\t\t   \t  implicit newline\n");

  // next shows issue with: COLUMNS=44  ./a.out
  //tabs_printf(handle, "12345678911234\f\f56789212345678931234567894   \t 40\n");

  //tabs_printf(handle, "plain: 1234567891123456789212345678931234567894   \t 40\n");
  //tabs_printf(handle, "BS:    123\b4567891123456789212345678931234567894123   \t 40\n");
  //tabs_printf(handle, "CR:\n");
  tabs_printf(handle, "CR:    123\r4567891123456789212345678931234567894123   \t 40\n");
  tabs_printf(handle, "4567891123456789212345678931234567894123   \t 40\n");
  tabs_printf(handle, "FF/VT: 123\f45678\v91123456789212345678931234567894   \t 40\n");
  tabs_printf(handle, "VT/FF: 123\v45678\f91123456789212345678931234567894   \t 40\n");
  //tabs_printf(handle, "bell:  123\a4567891123456789212345678931234567894   \t 40\n");
  tabs_printf(handle, "plain: 1234567891123456789212345678931234567894   \t 40\n");
  tabs_printf(handle, "\n\n\n");    // multiple \n
  tabs_printf(handle, "hello\nhello\n");
  tabs_printf(handle, "");
  tabs_printf(handle, "\t\thello\n"); // multiple \t
  tabs_printf(handle, "\t\t\t\t\t\thello\n"); // multiple \t

  //tabs_printf(handle, "single line with %% %d in it\n", 22);
  //tabs_printf(handle, "oneline\ntwoline\nthird start: ");
  //tabs_printf(handle, "tab_start\ttab_end\n");
  //tabs_printf(handle, "pickup here then tab_start\ttab_end\n");
//
  //tabs_printf(handle, "This is a wrap, without any special characters in it except for the last newline character here\n");
  //tabs_printf(handle, "This is a wrap, caused by tabs\t\t\t\t\t\t\t\t\t\tend of the wrap");
  //tabs_printf(handle, "\n\ndone\n");

  //tabs_printf(handle, "1234567891123456789212345678931234567894123456789512345678961234567897123456789812345678991234567890123456789112345678921234567893123456789412345678951234567896");
  //tabs_printf(handle, "\n\ndone\n");
  //tabs_printf(handle, "Lorem  ipsum  is  a  dummy \t   or  placeholder text commonly usedin graphic design, publishing, and web development. It is typically a corrupted version of De finibus bonorum et malorum\n");
  tabs_fclose(handle);

  return 0;
}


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

  // file(ref) = is not set

  left_margin(ref) = COLUMN_ONE;

  for (int i=0; i < MAX_TABS; i++) tab_stops(ref)[i] = INT_MAX;

  right_margin(ref) = COLUMN_MAX;
  char * temp = getenv("COLUMNS");
  if (temp != NULL) {
    isInteger(temp, &right_margin(ref));
  }

  position(ref)    = 1;  // Column #1

  return;
}

extern void tabs_set_left_margin(tabs_t handle, int left_margin) {
  i_tabs_t *ref = handle;

  if (left_margin <= 0) {
    fprintf(stderr, "Left margin must be greater than zero (0).\n");
  }
  left_margin(ref) = left_margin;
  return;
}

extern void tabs_set_right_margin(tabs_t handle, int right_margin) {
  i_tabs_t *ref = handle;

  if (right_margin <= left_margin(ref)) {
    fprintf(stderr, "Right margin must be greater than left margin.\n");
  }
  right_margin(ref) = right_margin;
  return;
}

// User's View:
//tabs is 1 relative
//tabs_set_stops(handle, column);

/// column == NULL;          No Tabs
/// column == {};            No Tabs
// column == {0, 1, 10, 0}  No Tabs, first must be 1.
// column == {1, 10, 0}        Tabs: 1, 10, MaxInt
// column == {2, 3, 22, 4, 6}  Tabs: 2, 3, 22, MaxInit

extern void tabs_set_stops(tabs_t handle, int column[]) {
  // Tabs are tab positions from 1 to MAX INT
  // No more that MAX_TABS
  // values of column[] MUST be:
  //   1. monitonically increasing
  //   2. > 0
  // Otherwise the sequence ends with MAX_INT

  i_tabs_t *ref = handle;
  int last;
  int first_valid;

  last = 1;

  if (column == NULL) {
    tab_stops(ref)[0] = INT_MAX;
    return;
  }

  if (column[0] < 1) {
    tab_stops(ref)[0] = INT_MAX;
    return;
  }

  for (int i=0; i < MAX_TABS - 1; i++) {
    tab_stops(ref)[i] = column[i];

    if (! (last < pos[i])) {
      tab_stops(ref)[i] = INT_MAX;
      break;
    }
 
    if (column[i] > right_margin(ref)) {
      tab_stops(ref)[i] = INT_MAX;
      break;
    }
    last = column[i];
  }
  tab_stops(ref)[MAX_TABS-1] = INT_MAX;
  return;
}

extern void tabs_set_stop_percent(tabs_t handle, int pos[]) {
  i_tabs_t *ref = handle;
  int length;
  int last;

  length = right_margin(ref) - left_margin(ref);

  last = 0;
  for (int i=0; i < MAX_TABS; i++) {
    tab_stops(ref)[i] = (pos[i] / length) + left_margin(ref);

    if (pos[i] == 0) break;

    if (pos[i] <= last) {
      fprintf(stderr, "tabs_set_stops: Tab-stop sequence in not accending.\n");
      tab_stops(ref)[i] = last;
    }
    if (pos[i] > 100) {
      fprintf(stderr, "tabs_set_stops: Tab-stop value greater than right margin.\n");
      tab_stops(ref)[i] = last;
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


#define merge

#define print_character(ref, char)     \
  fprintf(file(ref), "%s", char)
//  str++
//  end = 0

#define print_spaces(ref, count)       \
  for(int i=1; i < count; i++)         \
    fprintf(file(ref), "%c", '-')

#define print_string(ref, str, end)    \
  str[end]='\0';                       \
  fprintf(file(ref), "%s", str);       \
  str += end;                          \
  end = 0;

#define advance_carriage(ref, column)                  \
  print_spaces(ref, column - position(ref));   \
  position(ref) = column;                      \
  str++ ;                                      \
  break_point = 0;

#define print_LF(ref)                  \
  fprintf(file(ref), "\n");            \
  position(ref) = 1;                   \
  str++;                          

#define print_CR(ref)                  \
  print_spaces(ref, left_margin(ref)); \
  position(ref) = left_margin(ref);    \
  break_point = 0;




extern void tabs_printf(tabs_t handle, char *format, ...) {
  i_tabs_t *ref = handle;

  char *buffer;      // a copy of `format` with directives applied
  char *str;         // The string within the `buffer` being processed
  int  break_point;  // The last space in the `str`
  int  end;          // The last position within the `str` (being processed)

  // Process the directives (%) in format
  va_list ap;
  va_start(ap, format);
  vasprintf(&buffer, format, ap);
  va_end(ap);

  //////////////////////////////
  // Initialize
  str = buffer;
  break_point = 0;
  end = 0;

  // Initialize the Carriage Position
  if (position(ref) < left_margin(ref)) {
    print_CR(ref);
  }
  // if (position(ref) == COLUMN_ONE && left_margin(ref) != COLUMN_ONE) {
  //////////////////////////////




  // Process `str`, one character at a time
  // updating position(ref), and end
  // position() will be within the body of the loop
  while (str[end] != '\0') {
    switch (str[end]) {
      // case '\xxx'
      // what to do with the plethora of these

      case '\r':
        print_string(ref, str, end);
        fprintf(file(ref), "\r"); str++; end = 0;
        print_CR(ref);
        break;

      case '\b':  // back space
        position(ref) -= 1;   // Retreat one position
        end++;                // Advance the string
        break;

      case '\a':  // bell
      case '\f':  // form feed
      case '\v':  // vertical tab
        // position(ref) =   // Don't advance our position.
        end++;               // But advance the str
        break;

      case '\t':
        print_string(ref, str, end);  // does not include the '\t'

        // Consume subsequent '\t'
        int tab_count = 1;
        while(str[1] == '\t') {
          tab_count++;
          str++;
        }

        // At this point string is "\t...."

        // Apply tab_count tabs
        int column = tab_location(ref, tab_count);
        if (column < right_margin(ref)) {
          // we have room to print the tabs
          advance_carriage(ref, column);
          break;
        }

        // Effectively, we are at a new line
        str = consume_extra_whitespace(str);
       // but str[0] should be on white-space..

        str[0] = '\n';   // Insert implicit newline
        merge;

      case '\n':
        print_string(ref, str, end);  // does not include the '\n'

        // Consume subsequent '\n'
        while(str[1] == '\n') {
          fprintf(file(ref), "\n");
          str++;
        }
        print_LF(ref);

        // Are we done with the entire output
        if (str[0] == '\0') return;

        print_CR(ref);
        break;

      case ' ':
        break_point = end;
        for(; str[end+1] == ' '; end++) position(ref)++;
        merge;


      case '\'':
      case '\\':
      default:
        if (!isprint(str[end])) {
          fprintf(stderr, "Unsupported non-printable character (#%d) encountered\n", str[end]);
          exit(1);
        }

        if (position(ref) <= right_margin(ref)) {
          position(ref)++; end++;
          break;
        }

        /// the following would be better ???
        //position(ref)++; end++;
        //if (position(ref) < right_margin(ref)) {
        //  break;
        //}
  

        // W R A P functionality
        if (break_point == 0) {
          // The word is taking up the entire space
          // str[end] is the char right after the right margin
          break_point = end;      
        }

        // print str[0] ... str[break_point]
        // Setting end to break point means that I have
        // to rescan from  break_point ... old_end

        char temp;
        end   = break_point;
        temp  = str[end];

        // reach is the current position within the
        // str in which elements to the left have been
        // scanned already,

        print_string(ref, str, end);
        str = consume_extra_whitespace(str);
        // count the number of whitespaces
        // end = reach - count
        print_LF(ref);
        print_CR(ref);

        if (temp != ' ') {
          str--;
          str[0] = temp;
        }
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

static int tab_location(i_tabs_t *ref, int tab_count) {
  int i;
  int c;

  // First find the first tab stop that is greater than postion
  for (i=0; tab_stops(ref)[i] < right_margin(ref); i++) {
    if (tab_stops(ref)[i] > position(ref)) break;
  }
  // i is the first tab count

  for (c=1; c < tab_count; c++) {
    if (right_margin(ref) < tab_stops(ref)[i]) break;
    i++;
  }

  return position(ref) + 8 * tab_count;  // tab_stops(ref)[i];
}


static char * consume_extra_whitespace(char *str) {    
  // Consume subsequent space and tabs, 
  // leaving the last such character

  while (true) {
    switch (str[1]) {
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

