// Name: tabs.h
//
// Synopsis: A set of routines that aids in the output
//    of data in a tabular format.  The routines also
//    provides support for appropriate wrapping.
//
// Description:
//   It is typically that output contains tab. The tabs
//   are expanded to the appropriate amount of white space
//   as defined by the output device, such as the tty.
//
//   By default, each tab is expanded to 8 characters.
//
//   Via the utilty `tabs`, the tty can be configure to 
//   expand each tab to a particular column, or tab stop.
//   (This is akin to tab stops on an old fashion type-
//   writer.)
//
//   The includes rountines implements the functionaly of the 
//   `tabs` utility within the user program.
//
//   Additionally functionality is provide to allow the user
//      - to set a left margin
//      - to set a right margin
//
//   Automatic wrapping that honors the user-define margins
//   is perform.  As opposed to wrapping that might be performed
//   by the output device, e.g., the tty.
//
//   As shown via the diagram that follows:
//   
//     |  L->|  ^     ^  ^     ^      ^     |<-R   C->|
// 
//     L: Left Margin: number of spaces from Column #1
//     ^: tab stops: a sequence of column locations
//     R: Right Margin: number of spaces from Column #1
//     C: COLUMNS: the associated environment variable
//        defined the total width of the tty.
// 

#define MAX_TABS (20)

typedef void* tabs_t;

extern tabs_t tabs_fopen(FILE *file);
extern void tabs_reset(tabs_t handle);
extern void tabs_set_left_margin(tabs_t handle, int indent);   
extern void tabs_set_right_margin(tabs_t handle, int width);   
extern void tabs_set_stops(tabs_t handle, int pos[]);
extern void tabs_set_stop_percent(tabs_t handle, int pos[]);
extern void tabs_printf(tabs_t handle, char *format, ...);
extern void tabs_fclose(tabs_t handle);

