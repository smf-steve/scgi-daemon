// scanopt_internal.h

// External Global Variables:
//   defined to be in concert with getopt_long
//   these, however, need not be used.
extern char            *optarg;   // the argument of the option
extern char            *optname;  // the name of the option
extern int             optcount;  // number of times option used


// In lie of these variables the user should retreive thes values
//   from:  scanopt_result_t;
// This data structure provides additional information related to
// an option's usage.


// User provides three tables: names, usage, and variables
//
//  scanopt_names_t *names;        // Names associated with the option
//  scanopt_usage_t *usage;        // Usage (--help) Information
//  scanopt_variable_t *variable;  // Variable definition 
//
// These are wrapped upto a single table:
// option_t options;
//
// Which inturn is wrapped into an object-based object
// 
// scanopt_instance_t
//

typedef struct {
  int      id;                   // Unique identifier for the option
  char     name[20];             // Canonical name of option

  scanopt_names_t *names;        // Names associated with the option
  scanopt_usage_t *usage;        // Usage (--help) Information
  scanopt_variable_t *variable;  // Variable definition 

  // Working data:
  char           *optenv;                 // the env used to define the option
  int            optcount;                // command-line reference count
  char           *optarg;                 // The actual text string provided on the command line, subject to overwriting
  scanopt_value_t optval;                 // The optarg converted to the appropriate type
  char           **argArray;              // argv-style array of values
} option_t;


struct scanopt_instance_t {
  scanopt_value_t   value;       // currently not used
  int           count;
  int           onDup;
  int           maxDup;
  int           size;
  option_t      options[];
};


#define isEmptyString(s)  ((s != NULL) && (s[0] == '\0'))

#define ENV_MARKED_APPLIED  "";
#define isENV_MARKED(t)  isEmptyString(t)
  // An ENV has not been applied when optenv is NULL
  // If we have applied it, and it does not exist, 
  // we mark it as the empty string.
  // We attempt to apply the env:  _get, _next, _apply_env


// scanopt_names_t *names;
//
// The type field is a bit-field that determines
//   1. The KIND of options: basic,synonym, or complement
//   1. The ARG (basic option) is one of: non, required, optional
//
//    arg  =  00 00 00 xx  : SO_TYPE_BASIC:  xx is the ARG_TYPE
//    kind =  xx 00 00 00  : !SO_TYPE_BASIC: xx determines syn or comp
//    root =  00 xx xx xx  : !SO_TYPE_BASIC: xx xx xx is an option id

#define SO_NAME(item)  (item->name)

#define SO_TYPE(item)  (item->names->type)
#define SO_KIND(item)  (item->names->type & (0xFF << 24))
#define SO_ROOT(item)  (item->names->type & 0x00FFFFFF)
#define SO_ARG(item)   (item->names->type & 0xFF)


#define SO_NAME(item)         (item->name)
#define SO_NAME_LONG(item)    (item->names->longName)
#define SO_NAME_SHORT(item)   (item->names->shortName)
#define SO_NAME_ENV(item)     (item->names->envName)
#define SO_IS_NAME_ENV(item)  (SO_NAME(item)[0] != '-')

#define SO_USAGE(item)        (item->usage)
#define SO_USAGE_FORMAT(item) ((item->usage == NULL)?NULL:item->usage->format)
#define SO_USAGE_TEXT(item)   ((item->usage == NULL)?NULL:item->usage->text)

// scanopt_variables_t *variable;
#define SO_VARIABLE(item)          (item->variable)
#define SO_VARIABLE_TYPE(item)     (SO_VAL_TYPE(item->variable->type))
#define SO_VARIABLE_ADDRESS(item)  (item->variable->address)
#define SO_VARIABLE_DUP(item)      (SO_DUP_TYPE(item->variable->type))
#define SO_VARIABLE_INIT(item)     (item->variable->initValue)
#define SO_VARIABLE_DEFAULT(item)  (item->variable->defaultValue)

#define SO_IS_VARIABLE_FLAG(item)  ((item->variable->type == SO_FLAG) || (item->variable->type == SO_NFLAG))

#define SO_IS_OPTION(item)         (item->id != 0)
#define SO_IS_ROOT(item)           (SO_KIND(item) == SO_TYPE_BASIC)
#define SO_IS_BASIC(item)          (SO_KIND(item) == SO_TYPE_BASIC)
#define SO_IS_SYNONYM(item)        (SO_KIND(item) == SO_TYPE_SYN)
#define SO_IS_COMPLEMENT(item)     (SO_KIND(item) == SO_TYPE_COMP)

// definitions associated the variable->type
#define SO_VAL_TYPE(type)  (type & 0x00f0)
#define SO_VAL_MASK        (0xff0f)

#define SO_DUP_TYPE(type)  (type & 0x0f00)
#define SO_DUP_MASK        (0xf0ff)

#define SO_IS_DUP_APPEND(item) (SO_VARIABLE_DUP(item) == SO_DUP_APPEND)

#define SO_RESET_VARIABLE_TYPE(item, dup) \
  item->variable->type = (SO_VARIABLE_TYPE(item) & SO_DUP_MASK ) | dup



// Usage: print routines
extern void scanopt_usage_options(scanopt_t instance);
extern void scanopt_usage_envs(scanopt_t instance);


// Support Functions
// Find and search functions
extern option_t *find_id(int id, option_t options[]);
extern option_t *find_shortName(int ch, option_t options[]);
extern option_t *find_type(int type, option_t options[]);

extern scanopt_names_t    *find_id_names(int id, scanopt_names_t names[]);
extern scanopt_usage_t    *find_id_usage(int id, scanopt_usage_t usage[]);
extern scanopt_variable_t *find_id_variable(int id, scanopt_variable_t variable[]);

extern int isInteger(char *str, int *value);
extern int isLong(char *str, long *value);
extern int isFloat(char *str, float *value);
extern int isDouble(char *str, double *value);



extern int assign_canonical_name(option_t *id, scanopt_names_t *item);

// Subroutines to validate user tables
extern int validate_id(char *name, scanopt_names_t names[]);

extern int validate_names(char *name, option_t *item);
extern int validate_variable(char *name, option_t *item);
extern int validate_argument(char *name, option_t *item);

extern int validate_complements(option_t options[]);
