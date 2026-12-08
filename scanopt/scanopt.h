#include <getopt.h>
#define SET (1)
#define UNSET (0)

////////////////////////////////////////////////////////////////////////
// Scanopt is a library that aids in the process of
// managing command line options. Each command line
// option has three major properties:
//
//   1. the argument type: required, optional, and none
//   1. the value type: text, set and unset (for flags), count, and then
//                      int, long, float, and double.
//
//   1. the duplicative mode: overwrite, error, ignore, and append
//      - overwrite gives priority to the last definition
//      - ignore gives priority to the first definition
//      - append creates a list of each definition
//
//  Scanopt extends the functionality of `getopt`, which it uses
//  under the covers.  We have extended `getopt` by allowing the 
//  automatic conversion of a command line option to a specific type.
//  (The types are limited to C basic types.)  We have also included
//  the functionality to manage duplicative usage of types on the 
//  command line. 
//
/////////////////////////////////////////////////////////////////////////

// Scanopt functional is based upon the definition (by the user) of
// three tables.  Each of these tables are defined by array initialization
// with the last element filled with zeroes. The first table is required: 'scanopt_names_t'

// Use the following to support literal definition of an scanopt_t;
#define SO_TABLE_END() { 0 }

typedef struct {
  int      id;
  int      type;
  char     *longName;
  char     *shortName;
  char     *envName;
} scanopt_names_t;

// The type field is a bit-field that determines
//   1. If the option is a basic option, a synonym, or a complement
//   1. A basic option is one of: non, required, optional
//
//    type =  00 00 00 xx  : SO_TYPE_BASIC:  xx is the ARG_TYPE
//    type =  xx 00 00 00  : !SO_TYPE_BASIC: xx determines syn or comp

#define SO_SYNONYM(id) (SO_TYPE_SYN | id)
#define SO_SYN(id) SO_SYNONYM(id)

#define SO_COMPLEMENT(id) (SO_TYPE_COMP | id)
#define SO_COMP(id) SO_COMPLEMENT(id)

#define SO_TYPE_BASIC      (0x00 << 24)
#define SO_TYPE_SYN        (0x80 << 24)
#define SO_TYPE_COMP       (0x90 << 24)

#define SO_ARG_TYPE(var)   (var & 0x000f)
#define SO_ARG_NONE        (0x0000) //getopt.h equiv: no_argument
#define SO_ARG_REQUIRED    (0x0001) //getopt.h equiv: required_argument
#define SO_ARG_OPTIONAL    (0x0002) //getopt.h equiv: optional_argument


// Variable / Flag Definition 
typedef struct {
  int      id;
  int      type;           //
  void     *address ;      // Address in which the value is to be stored 
  char     *initValue;     // Initial value to the variable
  char     *defaultValue;  // Default value when a optional value is not present
} scanopt_variable_t;

// The type field is a bit-field that determines
//   - the type of the variable, and
//   - the mode for dealing with duplicative usage of an option

// Common variable types
////  The three default
#define SO_ARG        (SO_VAL_TEXT  | SO_DUP_OVERWRITE)
#define SO_OPTIONAL   (SO_VAL_TEXT  | SO_DUP_OVERWRITE)
#define SO_NONE       (SO_VAL_NULL  | SO_DUP_OVERWRITE)
////  The extended types
#define SO_FLAG       (SO_VAL_SET   | SO_DUP_OVERWRITE)
#define SO_NFLAG      (SO_VAL_UNSET | SO_DUP_OVERWRITE)
#define SO_COUNTER    (SO_VAL_COUNT | SO_DUP_OVERWRITE)
#define SO_ARRAY      (SO_VAL_ARRAY | SO_DUP_APPEND)

// Basic variable types
#define SO_VAL_TEXT        (0x0000)
#define SO_VAL_NULL        (0x0000)
#define SO_VAL_DEFAULT     (0x0000)
////  Associated with NO ARGS
#define SO_VAL_SET         (0x0010)  // Sets the value (to 1)
#define SO_VAL_UNSET       (0x0020)  // Clears the value (to 0)
#define SO_VAL_COUNT       (0x0030)  // Holds a count value
   // COUNT can be ARG_NONE, OPTIONAL, or REQUIRED
////  Associated with required and optional ARGS
#define SO_VAL_INT         (0x0040)
#define SO_VAL_LONG        (0x0050)
#define SO_VAL_FLOAT       (0x0060)
#define SO_VAL_DOUBLE      (0x0070)
#define SO_VAL_ARRAY       (0x0080)  // an array of text

// Duplication modes for variable types
#define SO_DUP_DEFAULT     (0x0000)  // The global default is OVERWRITE -- which can be overridden
#define SO_DUP_OVERWRITE   (0x0100)  // Use the LAST value associates with an option (DEFAULT)
#define SO_DUP_IGNORE      (0x0200)  // Use the First value associated with an option
#define SO_DUP_APPEND      (0x0300)  // Append the value so all duplicates can be   (presumes )
#define SO_DUP_ERROR       (0x0400)  // Emit an error upon a duplicate option

#define SO_DUP_MAX         (10)      // Maximum number of values that can be appended


// Usage (--help) Information
typedef struct {
  int      id;
  char     *format; // Format of the argument, e.g., "num" in --option num
  char     *text;   // Text description of the options
} scanopt_usage_t; 


typedef union  {
  char * sVal;  // string
  int    iVal;  // int
  long   lVal;  // long
  float  fVal;  // float
  double dVal;  // double
  char **aVal;  // array
} scanopt_value_t;

/////////////////////////////////////////


// External Global Variables: these are
//   - a re-assertion of such variables
//   - an extension of such variables
// from getopt_long
//
// Each defined after each call to scanopt_next

// Re-assertion:
extern char            *optarg;
extern int             optcount;   // Added
extern int             optind;     // ineffective
extern int             optopt;     // ineffective
extern int             optreset;  

typedef struct {
  int             id;
  int             opttype;    // this is the variable type.
                  

  int             optcount;   // the number of times the option was used
  char            *optname;   // the name of the option
  char            *optarg;    // the text of the option's argument
  scanopt_value_t optval;     // the converted value of 
  char            *optenv;    // the env used to define the option
} scanopt_result_t;



typedef struct scanopt_instance_t *  scanopt_t; 

// Scanopt Object creation/destruction
extern scanopt_t scanopt_new(scanopt_names_t names[], scanopt_usage_t usages[], scanopt_variable_t variables[]);
extern void scanopt_validate(scanopt_t instance);
extern void scanopt_destroy(scanopt_t instance);


// Operational Functions
extern int  scanopt_scan(scanopt_t instance, int argc, char *argv[]);
extern void scanopt_apply_environment(scanopt_t instance);

extern int scanopt_next(scanopt_t instance, int mode, scanopt_result_t *result);
extern int scanopt_get(scanopt_t instance, int id, scanopt_result_t *results);


#define SO_ID_ERROR     (0xffff)

//extern int  scanopt_next(scanopt_t instance, int mode);

#define SO_NEXT_RETURN_DEFINED  (0)   // options used on the command line
  // options that appeared on the command line or as an ENV variable
  // but not necessarily those that were provided with an initial value

#define SO_NEXT_RETURN_NOVAR (1)   
  // excludes those options that have a variable 

#define SO_NEXT_RETURN_NONE   (2)  // 
#define SO_NEXT_RETURN_ALL    (4)
  // if optcount == 0, then the item was not defined
  // its a way in which the programmer can say.
  // will if it was not on the command line then NOW do this..



// Usage related Functions
extern void scanopt_usage_options(scanopt_t instance, char *indent);
extern void scanopt_usage_envs(scanopt_t instance, char *indent);


// Miscellaneous Functions
extern void scanopt_set_ondup(scanopt_t instance, int value);
  // The default 'on duplication is "SO_DUP_OVERWRITE"
  // This functions changes the default to potentially:
  //   SO_DUP_OVERWRITE, SO_DUP_IGNORE, SO_DUP_APPEND, SO_DUP_ERROR 

