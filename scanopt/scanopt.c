// Name: scanopt.c
// Synopsis: A library for 'scan'ning command-line 'opt'ions
//
// Brief Description:
//   - an object based implementation to provide similar 
//     functionality as getopt_long
//   - provides short options, long options, and environment variables
//   - provides extend type of options: synonyms and complements
//   - provides value support for: flags, nflags, and counting values
//   - provides management of '--help' usage type information

#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <assert.h>
#include <sys/errno.h>

#include <getopt.h>
#include "scanopt.h"
//#include "scanopt_i.h"

// External Global Variables:
//   defined to be in concert with getopt_long
//   these, however, need not be used.
extern char            *optarg;   // the argument of the option
extern char            *optname;  // the name of the option
extern int             optcount;  // number of times option used

extern char            *optarg;
char                   *optname;
int                    optcount = 0;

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

// rework to have maxDup be set after creation
// recreate

extern void scanopt_set_maxdup(scanopt_t instance, int value);

// this should update any option with an arraytype to have
// it's structure build..
// otherwise the structure is NULL

//if onDup has a value of Array, then
//   we need to build array for all items that are default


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

#define SO_OPTION_NAME(item)  (item->name)

#define SO_OPTION_TYPE(item)  (item->names->type)
#define SO_OPTION_KIND(item)  (item->names->type & (0xFF << 24))
#define SO_OPTION_ROOT(item)  (item->names->type & 0x00FFFFFF)
#define SO_OPTION_ARG(item)   (item->names->type & 0xFF)


#define SO_NAME(item, tag)    (item->names->tag)
#define SO_NAME_LONG(item)    (item->names->longName)
#define SO_NAME_SHORT(item)   (item->names->shortName)
#define SO_NAME_ENV(item)     (item->names->envName)

// scanopt_variables_t *variable;
#define SO_VARIABLE(item)          (item->variable)
#define SO_VARIABLE_TYPE(item)     (SO_VAL_TYPE(item->variable->type))
#define SO_VARIABLE_ADDRESS(item)  (item->variable->address)
#define SO_VARIABLE_DUP(item)      (SO_DUP_TYPE(item->variable->type))
#define SO_VARIABLE_INIT(item)     (item->variable->initValue)
#define SO_VARIABLE_DEFAULT(item)  (item->variable->defaultValue)

#define SO_IS_VARIABLE_FLAG(item)  ((item->variable->type == SO_FLAG) || (item->variable->type == SO_NFLAG))

#define SO_IS_OPTION(item)             (item->id != 0)
#define SO_IS_OPTION_ROOT(item)        (SO_OPTION_KIND(item) == SO_TYPE_BASIC)
#define SO_IS_OPTION_BASIC(item)       (SO_OPTION_KIND(item) == SO_TYPE_BASIC)
#define SO_IS_OPTION_SYNONYM(item)     (SO_OPTION_KIND(item) == SO_TYPE_SYN)
#define SO_IS_OPTION_COMPLEMENT(item)  (SO_OPTION_KIND(item) == SO_TYPE_COMP)

// definitions associated the variable->type
#define SO_VAL_TYPE(type)  (type & 0x00f0)
#define SO_VAL_MASK        (0xff0f)

#define SO_DUP_TYPE(type)  (type & 0x0f00)
#define SO_DUP_MASK        (0xf0ff)

#define SO_IS_DUP_APPEND(item) (SO_VARIABLE_DUP(item) == SO_DUP_APPEND)

#define SO_RESET_VARIABLE_TYPE(item, dup) \
  item->variable->type = (SO_VARIABLE_TYPE(item) & SO_DUP_MASK ) | dup




// Support Functions
// Find and search functions
static option_t *find_id(int id, option_t options[]);
static option_t *find_shortName(int ch, option_t options[]);
static option_t *find_type(int type, option_t options[]);

static scanopt_names_t    *find_id_names(int id, scanopt_names_t names[]);
static scanopt_usage_t    *find_id_usage(int id, scanopt_usage_t usage[]);
static scanopt_variable_t *find_id_variable(int id, scanopt_variable_t variable[]);



static int isInteger(char * str, int * value);
static int isLong(char * str, long * value);
static int isFloat(char * str, float* value);
static int isDouble(char * str, double * value);


static int create_canonical_name(char *name, int id, scanopt_names_t *item);

// Subroutines to validate user tables
static int validate_id(char *name, scanopt_names_t names[]);

static int validate_names(char *name, option_t *item);
static int validate_variable(char *name, option_t *item);
static int validate_argument(char *name, option_t *item);

static int validate_complements(option_t options[]);



static void assign_variable(option_t *item, void *address);

static void define_option(option_t *item, int complement, char *value);

static void create_optstring(char *opt_string, int length, option_t options[]);
// generates the short form optstring as per `getopt_long`

static void create_longopt_struct(struct option *long_opt, int length, option_t options[]);
// generates the struct option as per `getopt_long`

static void create_longopt_string(char *opt_string, int length, option_t options[]);
// generates the long form optstring as per `getopt` command line
//   e.g., "flag,required:,optional::, ...."


// returns true if an env was applied
static int apply_env(option_t *item);
static int define_env(option_t *item, option_t options[]);
static void finalize_option(option_t *item, scanopt_result_t *result);



///////////////////////////////////////////////

extern scanopt_t scanopt_create(int size) {
  size_t  space;

  space = sizeof(struct scanopt_instance_t) + sizeof(option_t)*(size + 1);
  scanopt_t instance = calloc(space, sizeof(char));

  // instance->optvalue.sVal = NULL;
  // upon scanopt_next, should the optvalue structure be filled with all of the 
  // formally global variables associated with getopt_long
  //  if so then within main.c:   options.optarg, options. optval, etc. are defined

  instance->size   = size;
  instance->count  = 0;
  instance->onDup  = SO_DUP_OVERWRITE;
  instance->maxDup = SO_DUP_MAX;

  // The rest do not need to be initialized, since `calloc`
  // was used to allocate the spaces--all are zeros
  // for (int i = 0; i <= size; i++) {
  //   instance->options[i].id = 0;
  // }

  return instance;
}

extern void scanopt_destroy(scanopt_t instance) {
   free(instance);
}

static scanopt_usage_t usage_NULL[] = {{ 0 }};
static scanopt_variable_t variable_NULL[] = {{ 0 }};
extern scanopt_t scanopt_new(scanopt_names_t names[], scanopt_usage_t usage[], scanopt_variable_t variable[]) {

// Things that are ignored / not checked
//   superfluously defined variable or usage
//   multiple envNames of SYN and COMP (order matters)
//   uniqueness of names (order matters)
//   types of init and default match variable type
//   fields that are superfluous in some cases
  
  scanopt_t instance;
  option_t *options;
  option_t *item;

  int i;
  int isError = false;

  if (usage == NULL)    usage = usage_NULL;
  if (variable == NULL) variable = variable_NULL;

  for (i = 0; names[i].id > 0; i++);  // Determine the number of items: i
  instance = scanopt_create(i);

  options = instance->options;

  for (i = 0; names[i].id != 0; i++) {
    item = options+i; 
    
    // Create a canoical name for this option
    item->id = names[i].id; 
    isError  = create_canonical_name(item->name, item->id, names+i);
    isError  = validate_id(item->name, names+i);

    item->names = names+i;
    isError = validate_names(item->name, item);

    item->usage    = find_id_usage(item->id, usage);

    /////  Variable:  creation and checking
    item->variable = find_id_variable(item->id, variable);
    if (item->variable != NULL) {
      isError = validate_variable(item->name, item);
      // Validate the item->names with item->variable
      isError = validate_argument(item->name, item);
    }

    //// Working Data:
    //   set to zero (0) via mem allocation
    // item->optenv = NULL;
    // item->optcount = 0;
    // item->optarg = NULL
    // item->optval.iVal = 0;
    // if (int i = 0; i <= SO_DUP_MAX; i++) {
    //  item->argArray[i] = NULL;
    // }
  }

  // All options have been instantiate,
  //   --validate complements are set up correctly.
  isError = validate_complements(options);


  // Now initialize each options
  //  - includes setting variable to a null record if need be.
  for (int i = 0; options[i].id != 0; i++ ) {
    item = options+i;
    if (SO_VARIABLE(item) == NULL) {
      item->variable = variable_NULL+0;
    }
    if (SO_VARIABLE_INIT(item) != NULL) {
      if (SO_IS_VARIABLE_FLAG(item)) 
        define_option(item, true, SO_VARIABLE_INIT(item));
      else
        define_option(item, false, SO_VARIABLE_INIT(item));
    }
  }

  if (isError == true) {
    exit(1);
  }
  return instance;
}


char ** argArray_malloc(option_t *item, int size) {
  char ** block = NULL;

  if ((SO_VARIABLE_TYPE(item) == SO_VAL_ARRAY)   ||
    (SO_VARIABLE_DUP(item)  == SO_DUP_APPEND)) {
    block = malloc(sizeof(char *) * (size+1));
    for (int i = 0; i <= size; i++) {
      block[i] = NULL;
    }
    return block;
  }
  return NULL;
}

// Operational Functions
extern int scanopt_scan(scanopt_t instance, int argc, char *argv[]) {
  option_t      *options = instance->options;
  option_t      *item;

  // does optmax need to be moved to an extern to 
  // marry up with getopt_long?

  int           optmax = instance->size;

  int           isError = false;

  // onDup should be set to the instance default?
  // then reset by individual options?
  int           onDup;
  int           complement;

  extern int    optreset;
  extern int    optind;
  extern char   *optarg;

  // Variables associates with the use of `getopt_long`
  int           ch;
  char          opt_string[(optmax+1) * 3];
  struct option long_opts[optmax + 1];

  create_optstring(opt_string, (optmax+1) * 3, options);
  create_longopt_struct(long_opts, optmax + 1, options);

  opterr = 0;    // Disable messages
  optreset = 1;  // Ensure we start at the beginning
  while ((ch = getopt_long(argc, argv, opt_string, long_opts, NULL)) != -1) {
    // getopt_long return values:
    //   -1  : when argv list is exhausted
    //    0  : when a flag has been set... (will no happen in our case)
    // <256  : Short Option
    // >=256 : Long Options
    if (ch <= 0xff) {   // ShortOp was provided by the user
      switch (ch) {
        // If there is an error, should we return: SO_ID_ERROR

        case ':':
          fprintf(stderr, "%s: missing argument\n", argv[optind-1]);
          continue;      // or we are done with the loop?
          //return optind;
          break;

        case '?':
          fprintf(stderr, "%s: unknown option\n", argv[optind-1]);
          continue;     // or we are done with the loop?
          //return optind;
          break;

        default:
          item = find_shortName(ch, options);
          ch = item->id;
      }
    } else {
      ch = ch >> 8;
      item = find_id(ch, options);
    }
    //////////////////////////////////////////////

    assert(SO_IS_OPTION(item));
    assert(!SO_IS_OPTION_SYNONYM(item));

    complement = false;
    if (SO_IS_OPTION_COMPLEMENT(item)) {
      item = find_id(SO_OPTION_ROOT(item), options);
      complement = true;
    }
    item->optcount++;

    //////////////////////////////////////////////
    // First use of the option
    if (item->optcount == 1) {
      instance->count++;
      if (SO_VARIABLE_DUP(item) == SO_DUP_DEFAULT) {
        SO_RESET_VARIABLE_TYPE(item, instance->onDup);
      }
      item->argArray = argArray_malloc(item, instance->maxDup);

      define_option(item, complement, optarg);
      continue;
    }

    ///////////////////////////////////////////////
    // Subsequent use of the option

    switch (SO_VARIABLE_DUP(item)) {
      case SO_DUP_ERROR:
        fprintf(stderr, "%s: invalid duplicate use\n", item->name);
        isError = true;
        break;

      case SO_DUP_OVERWRITE:
      case SO_DUP_APPEND:
        define_option(item, complement, optarg);
        break;

      case SO_DUP_IGNORE:
        // skipping/ignoring the duplicate
        fprintf(stderr, "%s: ignoring duplicate use\n", item->name);
        break;
  
      default:
        assert(false);
    }
  }

  return optind;
}

// FOLLOW UP..  when error above...


extern int scanopt_get(scanopt_t instance, int id, scanopt_result_t *results) {
  option_t *options = instance->options;
  int      optmax = instance->size;  // ???

  option_t *item;
  int      complement;

  item = options;
  for (; SO_IS_OPTION(item); item ++) {
    if (item->id == id) break;
  }

  if (item->id != id) return -1;

  if (!SO_IS_OPTION_ROOT(item)) {
    return scanopt_get(instance, SO_OPTION_ROOT(item), results);
  }

  if ((item->optcount == 0) && (item->optenv == NULL))
    define_env(item, options);

  assign_variable(item, (void *) item->variable->address);

  finalize_option(item, results);
  optcount = item->optcount;
  optarg   = item->optarg;

  return (optcount > 0) ? true : false;
}

static void finalize_option(option_t *item, scanopt_result_t *result) {
  assert(SO_IS_OPTION_ROOT(item));

  assign_variable(item, (void *) &(item->optval));

  memset(result, 0, sizeof(scanopt_result_t));
  if (result != NULL) {
    result->id       = item->id;      // this is the return value
    result->opttype  = SO_VAL_TYPE(item->variable->type);
    result->optname  = SO_OPTION_NAME(item);  // well okay
    result->optarg   = item->optarg;  // last seen
    result->optval   = item->optval;  // what has been converted
    result->optcount = item->optcount;
    result->optenv   = item->optenv;
    result->argArray = item->argArray;

    if (isENV_MARKED(result->optenv)) {
      result->optenv = NULL;
    }
  }
  
  return; 
}


extern int scanopt_next(scanopt_t instance, int mode, scanopt_result_t *results) {
  option_t *options = instance->options;
  int      optmax = instance->size;

  option_t *item;
  int      complement;

  static int current_index = 0;
  static int initialized = false;

  if (initialized == false) {
    initialized = true;
    current_index = 0;
    if (mode ==  SO_NEXT_RETURN_ALL)       {
      // Note if the results is NULL, then 
      // optarg is either the last valid value
      //     or is the default value;
      fprintf(stderr, "Warning: scanopt_next: return all with NULL result\n");
    }
  }

  ///////////////////
  do {
    option_t *leaf;

    item = options+current_index; current_index++;

    if (! SO_IS_OPTION(item)) return -1;

    if (! SO_IS_OPTION_ROOT(item)) continue;

    if ((item->optcount == 0) && (item->optenv == NULL))
      define_env(item, options);

    assert(SO_IS_OPTION_ROOT(item));

    assign_variable(item, (void *) item->variable->address);
    switch (mode) {
      case SO_NEXT_RETURN_NOVAR:
        if (SO_VARIABLE_ADDRESS(item) != NULL) continue;
        /* merge; */

      case SO_NEXT_RETURN_DEFINED: {
          int isDefined = false;

          if (item->optcount > 0) isDefined=true;
          if ((SO_VARIABLE_INIT(item) != NULL)) isDefined=true;
          if (SO_IS_VARIABLE_FLAG(item)) {
            if (item->optval.iVal == 0) isDefined=false;
            if (item->optval.iVal == 1) isDefined=true;
          }
          if (isDefined == false) continue;
        }
        /* merge; */

      case SO_NEXT_RETURN_ALL:
        finalize_option(item, results);
        optcount = item->optcount;
        optarg = item->optarg;   // to be compatible with getopt_long
        return item->id;
        break;

      case SO_NEXT_RETURN_NONE: 
         continue;
    }
  } while (true);

  assert(false);
  return -1;
}

  
void print_option_shortName(char *name, int type, char *format, void * next) {

  if (name != NULL) {
    fprintf(stdout, "-%s", name);
 
    switch(type) {
      case SO_ARG_OPTIONAL:
        // no space before the option
        fprintf(stdout, "[%s]", format);
        break;

      case SO_ARG_REQUIRED:
        fprintf(stdout, " %s", format);
        break;

      default:
        break;
    }
    if (next != NULL) {
      fprintf(stdout, ", ");
    }
  }
  return;
}

void print_option_longName(char *name, int type, char *format, void * next) {

  if (name != NULL) {
    fprintf(stdout, "--%s", name);
 
    switch(type) {
      case SO_ARG_OPTIONAL:
        fprintf(stdout, "[=%s]", format);
        break;

      case SO_ARG_REQUIRED:
        fprintf(stdout, "=%s", format);
        break;

      default:
        break;
    }
    if (next != NULL) {
      fprintf(stdout, ", ");
    }
  }
  return;
}

void print_indent_level(int level) {
  for (int i=0; i < level; i++) fprintf(stdout, "  ");
    return;
}

void print_option_text(char *text, int indent_level){
  // COLUMNS=80
  // set max to be .75% --> 60

  if (text != NULL) {
    print_indent_level(indent_level);
    fprintf(stdout, "%s\n", text);
// this is where we can block things

  }

}
void print_option_default(char *text){
  if(text != NULL) {
    fprintf(stdout, "\t\t(Default: %s)", text);
  }
  return;
}

void print_option_init(char *init, int type, int indent_level) {
    if(init != NULL){
      switch (type)  {
        case SO_VAL_NULL:
        case SO_VAL_ARRAY:
        case SO_VAL_SET:
          break;

        case SO_VAL_UNSET:
          print_indent_level(indent_level);
          fprintf(stdout, "NFlag initialized to: set\n");
          break;

        case SO_VAL_COUNT:
          print_indent_level(indent_level);
          fprintf(stdout, "Counter initialized to: %s)\n", init);
          break;

        default:
          print_indent_level(indent_level);
          fprintf(stdout, "Initialized to: %s\n", init);
          break;
      }
    }
  return;
}

//    if (SO_VARIABLE_DEFAULT(item) != NULL) {
//      assert(SO_OPTION_ARG(item) == SO_ARG_OPTIONAL);
//      fprintf(stdout, "\t\t(Default: %s)", SO_VARIABLE_DEFAULT(item));
//    }
//    fprintf(stdout, "\n");


void print_option_env(char *name, int indent_level) {
  if (name != NULL) {
    print_indent_level(indent_level);
    fprintf(stdout, "Environment Variable: %s\n", name);
  }
  return;
}

char * format_blah(int type, char *format) {
  if (format != NULL)  {
    return format;
  } else {
    switch (type) {
      //case SO_VAL_SET:    init="unset";      break;
      //case SO_VAL_UNSET:  init="set";        break;
      case SO_VAL_COUNT:  format="<int>";    break;
      case SO_VAL_INT:    format="<int>";    break;
      case SO_VAL_LONG:   format="<long>";   break;
      case SO_VAL_FLOAT:  format="<float>";  break;
      case SO_VAL_DOUBLE: format="<double>"; break;
      default: 
        format="<arg>";
        break;
    }
  }
  return format;
}

extern void scanopt_usage_options(scanopt_t instance, char *indent) {
  option_t *item    = instance->options;
  int      optmax   = instance->size;
  char     *format; // arg format
  char     *init;   // initialization value

  option_t *next;
  option_t *complement;
  option_t *synonym;
  int type;

  scanopt_usage_t *usage;

  fprintf(stdout, "OPTIONS\n");

  for (; item->id != 0; item++) {
    if (! SO_IS_OPTION_ROOT(item)) continue;

    usage = item->usage;
    if (usage == NULL) continue;

    // must have at least a longName or shortName to be a proper option
    //  name[0] == '-'
    if ((SO_NAME_LONG(item) == NULL) && (SO_NAME_SHORT(item) == NULL)) {
      continue;
    }

    type  = SO_OPTION_ARG(item);
    init  = SO_VARIABLE_INIT(item);

    format = format_blah(SO_VARIABLE_TYPE(item), usage->format);


    // Following???
    //if (complement != NULL) {
    //  init=item->name;
    //}




    // At this point the following three things are defined:a
    // the type of the option: used the same for all options associated with the root
    // the format of the option: used the same for all options associted with the root
    // the initial value: not sure now, but is only presented with the root ...

    // Primary/Root Name

    next = item;

    // Print top-line 
    print_indent_level(1);
    print_option_shortName(SO_NAME_SHORT(next), type, format, (void *) SO_NAME_LONG(next));
    print_option_longName(SO_NAME_LONG(next), type, format, (void *) NULL);      
    print_option_default(SO_VARIABLE_DEFAULT(item));
    fprintf(stdout, "\n");

    print_option_text(item->usage->text, 2);

    print_option_init(SO_VARIABLE_INIT(item), type, 3);
    print_option_env(SO_NAME_ENV(item), 3);


    /// Synonms via indention
    char df[80];

    df[0] = '\0';
    next = find_type(SO_SYN(item->id), item);
    if (next != NULL) {
      if (SO_NAME_LONG(item) != NULL) 
        sprintf(df, "\t\t(Synonym of --%s)\n", SO_NAME_LONG(item));
      else 
        sprintf(df, "\t\t(Synonym of -%s)\n", SO_NAME_SHORT(item));
      fprintf(stdout, "\n");        
    }
    while (next != NULL) {
      print_indent_level(2);
      print_option_shortName(SO_NAME_SHORT(next), type, format, (void *) SO_NAME_LONG(next));
      print_option_longName(SO_NAME_LONG(next), type, format, (void *) NULL); 
      // (Synonom of root)
      fprintf(stdout, "%s", df);
      //print_option_default(SO_OPTION_DEFAULT(item), 2)

//    //also next->usage could be null
      //print_option_text(next->usage->text, 3);

      //print_option_init();  -- if not ROOT, skipp.
      print_option_env(SO_NAME_ENV(next), 4);   

      next = find_type(SO_SYN(item->id), next+1);
    }

    // Complements
    next = find_type(SO_COMP(item->id), item);
    if (next != NULL) {
      if (SO_NAME_LONG(item) != NULL) 
        sprintf(df, "\t\t(Complement of --%s)\n", SO_NAME_LONG(item));
      else 
        sprintf(df, "\t\t(Complement of -%s)\n", SO_NAME_SHORT(item));
      fprintf(stdout, "\n");
    }    
    while (next != NULL) {
      print_indent_level(2);
      print_option_shortName(SO_NAME_SHORT(next), type, format, (void *) SO_NAME_LONG(next));
      print_option_longName(SO_NAME_LONG(next), type, format, (void *) NULL); 
      //  (complement of root)
      //  print_option_default()
      fprintf(stdout, "%s", df);

      print_option_text(next->usage->text, 3);
    
      //print_option_init();
      print_option_env(SO_NAME_ENV(next), 4);
      next = find_type(SO_COMP(item->id), next+1);
    }
    fprintf(stdout, "\n");
  }
  return;
}


    
void print_option_envName(char *name, int type, char *format, char *indent) {

  fprintf(stdout, "%s%s=", indent, name);
  switch(type) {
    case SO_ARG_NONE: break;

    case SO_ARG_OPTIONAL:
      fprintf(stdout, "[%s]", format);
      //if (SO_VARIABLE_DEFAULT(item) != NULL) {
      //  fprintf(stdout, "%s(Default %s=%s)", indent, format, SO_VARIABLE_DEFAULT(item));
      //}
      break;

    case SO_ARG_REQUIRED:
      fprintf(stdout, "%s", format);
      break;
  }
  return;
}


extern void scanopt_usage_envs(scanopt_t instance, char *indent) {
  option_t *item   = instance->options;
  char     *format;
  int       covered;

  fprintf(stdout, "ENVIRONMENT\n");

  // Process all of the envs that are NOT covered
  item   = instance->options;
  for (; item->id != 0; item++) {
    if (SO_NAME_ENV(item) == NULL) continue;
    if (!SO_IS_OPTION_ROOT(item)) continue; 

    covered = strcmp(item->name, SO_NAME_ENV(item));
    if (covered) continue;

    format = format_blah(SO_VARIABLE_TYPE(item), item->usage->format);
    print_option_envName(SO_NAME_ENV(item), SO_OPTION_TYPE(item), format, indent);  //  Env=<format>
    // validate type


    if (item->usage->text != NULL) {
      fprintf(stdout, "\n%s%s%s\n", indent, indent, item->usage->text);
    }
    if ( SO_VARIABLE_INIT(item) != NULL) {
       fprintf(stdout, "%s%s%sInitialized: %s\n", indent, indent, indent, SO_VARIABLE_INIT(item));
    }
    fprintf(stdout, "\n");
  }

  // Process all the envs that are covered
  item   = instance->options;
  for (; item->id != 0; item++) {
    if (SO_NAME_ENV(item) == NULL) continue;

    //ID, SYN(id), NULL, NULL, "env"   --> See --d
    //ID, COMP(id), NULL, NULL, "env"  --> See --d   (Complement)
    int covered = strcmp(item->name, SO_NAME_ENV(item));
    if (!covered) continue;


    print_option_envName(SO_NAME_ENV(item), SO_OPTION_TYPE(item), format, indent);  //  Env=<format>

    option_t *root = item;
    if (!SO_IS_OPTION_ROOT(item)) {
      root = find_id(SO_OPTION_ROOT(item), instance->options);
    }

    fprintf(stdout, "\t\t");
    if (SO_NAME_LONG(root) != NULL) 
      fprintf(stdout, "See --%s above.", SO_NAME_LONG(root));
    else 
      fprintf(stdout, "See -%s above.", SO_NAME_SHORT(root));

    if (SO_IS_OPTION_COMPLEMENT(item)) {
      fprintf(stdout, "  (Complement)\n");
      if (item->usage->text != NULL) {
        fprintf(stdout, "%s%s%s%s", indent, indent, indent, item->usage->text);
      }
    }
    fprintf(stdout, "\n");
  }
}




// set the global default for action to take on duplicate
extern void scanopt_set_ondup(scanopt_t instance, int value) {

  switch (value) {
    case SO_DUP_OVERWRITE:
    case SO_DUP_IGNORE:
    case SO_DUP_ERROR:
    case SO_DUP_APPEND:
      instance->onDup = value;
      break;

    default:
      fprintf(stderr, "Unknown directive associated with duplicate options.\n");
      exit(1);
  }
}

extern void scanopt_set_maxdup(scanopt_t instance, int value) {

  if (value > 0) instance->maxDup = value;
  else {
    fprintf(stderr, "Invalid value for maxDup options.\n");
    exit(1);
  }
  return;
}


extern void scanopt_apply_environment(scanopt_t instance) {
  option_t *item = instance->options;;

  for (; SO_IS_OPTION(item); item ++) {
    if (! SO_IS_OPTION_ROOT(item)) continue;
    if ((item->optcount == 0) && (item->optenv != NULL))
      apply_env(item);
  }
}

///  STATIC FUNCTIONS 

// Search functions
static scanopt_usage_t *find_id_usage(int id, scanopt_usage_t usage[]) {
  scanopt_usage_t *usage_p;

  for (usage_p = usage; usage_p->id != 0; usage_p++) {
    if (usage_p->id == id) return usage_p;
  }
  return NULL;
}

static scanopt_variable_t *find_id_variable(int id, scanopt_variable_t variable[]) {
  scanopt_variable_t *var_p;

  for (var_p = variable; var_p->id != 0; var_p++) {
    if (var_p->id == id) return var_p;
  }
  return NULL;
}


static option_t *find_id(int id, option_t options[]) {

  for (int i = 0; options[i].id != 0; i++ ) {
    if (options[i].id == id) return &(options[i]);
  }
  return NULL;
}


static scanopt_names_t *find_id_names(int id, scanopt_names_t names[]) {

  for (int i = 0; names[i].id != 0; i++ ) {
    if (names[i].id == id) return &(names[i]);
  }
  return NULL;
}


static option_t *find_type(int type, option_t options[]) {
  option_t   *item = options;

  for (; item->id != 0; item++) {
    if (SO_OPTION_TYPE(item) == type) return item;
  }
  return NULL;
}

static option_t *find_shortName(int ch, option_t options[]) {
  option_t        *item;
  scanopt_names_t *names;

  for (int i = 0; options[i].names != 0; i++ ) {
    item = options+i;
    names = item->names;

    if (names->shortName == NULL)  continue;
    if (names->shortName[0] == ch) {
      item  = options+i;
      if (SO_IS_OPTION_SYNONYM(item)) {
        item = find_id(SO_OPTION_ROOT(item), options);
      }
      return item;
    }
  }
  return NULL;
}


///////////////////////////////////////////////////////
// STATIC Support Functions
///////////////////////////////////////////////////////
static void define_option(option_t *item, int complement, char *value) {
  // Update the 'value' base upon
  //   case
  //      required_multiple: copy value    to item->optarg
  //      required:          copy value    to item->optarg
  //      optional_present:  copy value    to item->optarg
  //      optional_missing:  copy default  to item->optarg
  //      none:              nothing       but address SET/UNSET

  switch (SO_OPTION_ARG(item)) {
    case SO_ARG_NONE:
      switch (SO_VARIABLE_TYPE(item)) { 
        case SO_VAL_SET:
          // item->optarg      = (complement == false) ? "1" : "0";
          item->optval.iVal = (complement == false) ?  1  :  0 ;
          break;

        case SO_VAL_UNSET:
          // item->optarg      = (complement == false) ? "0" : "1";
          item->optval.iVal = (complement == false) ?  0  :  1 ;
          break;

        case SO_VAL_COUNT:
          // If this is the first time, initialize iVal
          // if (item->optcount == 1) 
          //  item->optval.iVal = atoi(SO_VARIABLE_INIT(item));
          item->optval.iVal ++;
          break;

        default: 
          break;
      }
      item->optarg = NULL;
      break;

    case SO_ARG_OPTIONAL:
      if (value == NULL) {
        value = SO_VARIABLE_DEFAULT(item);
      }
      // merge;

    case SO_ARG_REQUIRED:
      // Note: an optional value, by definition, is present
      // when we have either SO_VAL_COUNT or SO_VAL_ARRAY
      // which is validated within scanopt_validate.
      if (SO_VARIABLE_TYPE(item) == SO_VAL_COUNT) {
        int v;
        if (! isInteger(value, &v)) {
          fprintf(stderr, "%s: argument must be an integer\n", item->name);
          exit(1);
        }
        if (item->optcount == 1) 
          item->optval.iVal = atoi(SO_VARIABLE_INIT(item));
        item->optval.iVal += v;
      }
      item->optarg = value;
      break;
      
    default:
      assert(false);
      break;
  }

  if ((SO_VARIABLE_TYPE(item) == SO_VAL_ARRAY)   ||
      (SO_VARIABLE_DUP(item)  == SO_DUP_APPEND)) {
    item->argArray[item->optcount-1] = value;
  }
  return;
}

// Defines item->optarg = ENV, 
static int define_env(option_t *item, option_t options[]) {
  option_t *leaf;
  int      complement;
  int      leaf_type;

  assert((item->optcount == 0) && (item->optenv == NULL));

  if (apply_env(item)) return true;
 
  for (leaf = options; SO_IS_OPTION(leaf) != 0; leaf++) {
    if (SO_IS_OPTION_ROOT(leaf)) continue;
    if (SO_OPTION_ROOT(leaf) != item->id) continue;
    
    ////
    // Apply the SO_COMPLEMENT or SO_SYNONYM Environment Variable
    //     Need to temporarily make the type of the leaf item 
    //     to the root item.
    leaf_type = leaf->names->type;
    leaf->names->type = item->names->type;
    if (apply_env(leaf)) {
      leaf->names->type = leaf_type;

      complement = SO_IS_OPTION_COMPLEMENT(leaf);

      item->optcount++;
      item->optenv = SO_NAME_ENV(leaf);
      define_option(item, complement, leaf->optarg);

      return true;
    }
    // Reset the SO_COMPLEMENT or SO_SYNONYM Environment Variable
    leaf->names->type = leaf_type;
    leaf->optcount = 0;
  }
  item->optenv = ENV_MARKED_APPLIED;
  return false;
}


static int apply_env(option_t *item) {
  char *envName;
  char *envValue;

  assert(item->optcount == 0);
  assert(SO_IS_OPTION_ROOT(item));
    // If it was a non-root from an define_env
    // It should have been temporally updated before the call.

  item->optenv = ENV_MARKED_APPLIED;

  envName = SO_NAME_ENV(item);
  if (envName == NULL) return false;

  envValue = getenv(envName);
  if (envValue == NULL) return false;

  // policy:
  //   empty string is higher priority over NULL value
  //   except if we expect a NULL value...
  //   i.e., the SO_ARG_NONE should reset "" to NULL
  //   otherwise allow the type conversion at the end
  //   be used to detect what to do.
  // 
  //   we could "improve" conversion to say what to do
  //   if we have a empty string
  //     e.g., optional with a default value -- use the value

  if (isEmptyString(envValue)) {
    switch (SO_OPTION_ARG(item)) {
      case SO_ARG_NONE:
        envValue = NULL;
        break;

      case SO_ARG_OPTIONAL:
        // if we expect a text string, leave it along
        // otherwise, interpret the empty string as NULL
        if (SO_VARIABLE_TYPE(item) != SO_VAL_TEXT)
          envValue = NULL;
        break;

      case SO_ARG_REQUIRED:
        // if we expect a text string, an empty string is okay
        // if we expect a non-text string, then we need a non-empty string to convert
        if (SO_VARIABLE_TYPE(item) != SO_VAL_TEXT) {
          fprintf(stderr, "%s: required value is missing\n", envName);
        }
        break;

      default:
        assert(false);
    }
  }
  item->optcount++;
  item->optenv = envName;
  define_option(item, /*complement*/ false, envValue);
  return true;
}


static void assign_variable(option_t *item, void *address) {
  int  type;
  char *str = item->optarg;
  char *endptr;

  if (address == NULL) return;

  switch (SO_VARIABLE_TYPE(item)) {
    case SO_VAL_TEXT:   
      (* (char **) address) = (char *) str;    break;

    case SO_VAL_SET:
    case SO_VAL_UNSET:
    case SO_VAL_COUNT:  
      (* (int *) address) = item->optval.iVal; break;

    case SO_VAL_ARRAY:  
      (* (char ***) address) = item->argArray; break;

    default:
      if (isEmptyString(str)) {
        fprintf(stderr, "%s: Invalid Empty String as argument\n", item->name);
        exit(1);
      }

      switch (SO_VARIABLE_TYPE(item)) {
        case SO_VAL_INT: 
          (* (int *) address) = strtol(str, &endptr, 0);
          break;

        case SO_VAL_LONG:
          (* (long *) address) = strtol(str, &endptr, 0);
          break;

        case SO_VAL_FLOAT:
          (* (float *) address) = strtof(str, &endptr);
          break;

        case SO_VAL_DOUBLE:
          (* (double *) address) = strtod(str, &endptr);          
          break;

        default:
          assert(false);
      }
      if (endptr[0] != '\0') {
        fprintf(stderr, "%s: Argument \"%s\" is not of the correct type\n", item->name, str);
        exit(1);
      }
  }
  return;
}


static void create_optstring(char *opt_string, int length, option_t options[]) {
  // Example generated opt_string: ":+b:c::d:e:fhl:p:s:e:w:vV"

  int x; // index into opt_string
  int i; // index into options
  scanopt_names_t *names;
  option_t *item;

  opt_string[0] = '+';  // halt on first non-option argument
  opt_string[1] = ':';  // suppress error messages
  x = 2;

  for (item = options; SO_IS_OPTION(item); item ++) {
    names = item->names;

    if (names->shortName != NULL) {
      opt_string[x] = names->shortName[0]; x++;
      switch (SO_OPTION_ARG(item)) {
        case SO_ARG_NONE:  break;
        case SO_ARG_OPTIONAL:
          opt_string[x] = ':'; x++;
          // merge;
        case SO_ARG_REQUIRED:
          opt_string[x] = ':'; x++;
          break;

        default:
          // The item is non-root item.  So skip it.
          break;
      }
    }
  }
  opt_string[x] = '\0';
  return;
}


static void create_longopt_struct(struct option *long_opt, int length, option_t options[]) {
  scanopt_names_t *names;
  option_t        *item;

  int x; // index into long_opt
  int i; // index into options
  int id;
  int type;

  // generates the 'struct option' as per the `getopt_long` C API
  x = 0;
  for (i = 0; options[i].id != 0; i++) {
    item  = options+i;
    names = options[i].names;

    if (names->longName == NULL) continue;

    id   = names->id;
    type = names->type;

    if (SO_IS_OPTION_SYNONYM(item)) {    
      id = SO_OPTION_ROOT(item);
      item = find_id(id, options);
      type = SO_OPTION_ARG(item);
    }

    long_opt[x].name    = names->longName;
    long_opt[x].has_arg = type;
    long_opt[x].flag    = NULL;
    long_opt[x].val     = id << 8;
    x++;
  }
  memset( (void *) (long_opt+x), 0, sizeof(struct option));

  assert(x < length);
  return;
}


static int isInteger(char * str, int * value_p) {
  char *endptr;
  int  value;

  value = strtol(str, &endptr, 0);
  if (isEmptyString(str)) return false;
  if (endptr[0] != '\0')  return false;

  if (value_p != NULL) (*value_p) = value;

  return true;
}


//////////////////////////////////////
//  Validation Checks

#define SO_DEFINE_NAME(names) ((names->longName  != NULL)? names->longName : \
                              ((names->shortName != NULL)? names->shortName : names->envName))

static int create_canonical_name(char *name, int id, scanopt_names_t *names) {
  int isError = false;
  char *ptr_name;

  // Canonical Name of an item is one of it's given names.
  // Order of preference is:
  //    longName, shortName, envName, (error) "Option #{id}"
  


//((names->longName  != NULL)? names->longName : \


  ptr_name = SO_DEFINE_NAME(names);




  if (ptr_name == NULL) {
    snprintf(name, 20, "Option #%d", id);
    fprintf(stderr, "%s: needs a name\n", name);
    isError = true;
  } else {
    name[0] = '-';
    strncpy(name+1, ptr_name, 20);
  }
  return isError;
}


static int validate_id(char *name, scanopt_names_t names[]) {
  scanopt_names_t *item = names;
  int isError = false;

  //  Each ID must be a positive integer
  //  Each ID must be unique
  if (item->id <= 0) {
    fprintf(stderr, "%s: id must be a positive integer\n", name);
    isError = true;
  }
  if (find_id_names(item->id, item+1) != NULL) {
    fprintf(stderr, "%s: must have a unique id\n", name);
    isError = true;
  }
  return isError;
}

#define CheckEmptyString(name, variable, value) \
  if (isEmptyString(value)) { \
    fprintf(stderr, "%s: %s name can't be the empty string\n", name, variable);\
    isError = true; \
  }

static int validate_names(char *name, option_t *item) {
  scanopt_names_t *names = item->names;
  int isError = false;

  // Names can't be empty strings: NULL is okay
  // shortName must be a single character
  // shortName is can't be certian characters
  // Basic Type is restricted to: 0, 1, 2
  // Extend Type is restricted to: SYNONYM or COMPLEMENT

  CheckEmptyString(name, "Long", names->longName);
  CheckEmptyString(name, "Short", names->shortName);
  CheckEmptyString(name, "Env", names->envName);

  if (names->shortName != NULL) {
    if (names->shortName[1] != '\0') {
       fprintf(stderr, "%s: short name must be a single character\n", name);
       isError = true;
    }
    switch (names->shortName[0]) {
      case '?':
      case ':':
      case '-':
      case '+':
        fprintf(stderr, "%s: invalid character ('%c') used as a short option\n", 
                        name, names->shortName[0]);
        isError = true;
        break;  
    }
  }
  switch (SO_OPTION_KIND(item)) {
    case SO_TYPE_SYN:
    case SO_TYPE_COMP:
      break;

    case SO_TYPE_BASIC:
      switch(SO_OPTION_ARG(item)) {
        case SO_ARG_NONE:
        case SO_ARG_OPTIONAL:
        case SO_ARG_REQUIRED:
          break;
       default:
         fprintf(stderr, "%s: has an invalid argument type\n", name);
         isError = true;
        break;
      }
      break;
    default:
      fprintf(stderr, "%s: has an invalid argument type\n", name);
      isError = true;
      break;
  }
  return isError;
}


static int validate_variable(char *name, option_t *item) {
  int isError = false;

  // If item is a BASIC type, it can't have a variable record
  // VARIABLE TYPE CONSTRAINTS
  //   SO_ARRAY: 
  //     default: NULL
  //   SO_SET/SO_UNSET:  
  //     init: NULL, 0, 1; with default=0/1
  //     default: NULL
  //   SO_COUNT:  
  //     init: NULL or an int; with default=0
  //     default: NULL or an int; with default=1

  if (!SO_IS_OPTION_BASIC(item)) {
    if (item->variable != NULL) {
        fprintf(stderr, "%s: must not have an associated variable entry\n", name);
        isError = true;
    }
    return isError;
  }

  switch (SO_VARIABLE_TYPE(item)) {
    case SO_VAL_ARRAY:
      if (SO_VARIABLE_DEFAULT(item) != NULL) {
        fprintf(stderr, "%s: invalid default value specified\n", name);
        isError = true;
      }
      break;

    case SO_VAL_COUNT:
      if (SO_VARIABLE_INIT(item) == NULL) {
        SO_VARIABLE_INIT(item) = "0";
      }
      if (! isInteger(SO_VARIABLE_INIT(item), NULL)) {
        fprintf(stderr, "%s: initial value is not an integer\n", name);
        isError = true;
      }
      if (SO_VARIABLE_DEFAULT(item) == NULL) {
        SO_VARIABLE_DEFAULT(item) = "1";
      }
      if (! isInteger(SO_VARIABLE_INIT(item), NULL)) {
        fprintf(stderr, "%s: default value is not an integer\n", name);
        isError = true;
      }
      break;

    case SO_VAL_SET:
      if (SO_VARIABLE_INIT(item) == NULL) {
        SO_VARIABLE_INIT(item) = "0";
      }
      // merge;

    case SO_VAL_UNSET:
      if (SO_VARIABLE_INIT(item) == NULL) {
        SO_VARIABLE_INIT(item) = "1";
      }
      {
        int value = -1;;
        if (! isInteger(SO_VARIABLE_INIT(item), &value)) {
          fprintf(stderr, "%s: initial value must be either 0 or 1\n", name);
          isError = true;
        } else {
          if ((value != 0) && (value != 1)) {
            fprintf(stderr, "%s: initial value must be either 0 or 1\n", name);
            isError = true;
          }
        }
      }
      if (SO_VARIABLE_DEFAULT(item) != NULL) {
        fprintf(stderr, "%s: invalid default value provided\n", name);
      }
      break;

    default:
      break;
  }

  if ((SO_VARIABLE_ADDRESS(item)) && (SO_VARIABLE_INIT(item) == NULL)){
    fprintf(stderr, "%s: corresponding variable must have an initial value\n", name);
    isError = true;
   }
   return isError;
}

static int validate_argument(char *name, option_t *item) {
  int isError = false;

  assert(item->variable != NULL);

  // Variable CONSTRAINTS
  //    ARG_TYPE         VAL_TYPE      INITIAL        DEFAULT
  //    no_argument,     SET | UNSET,  initial value
  //    option_argument,           *,  initial value, default value
  //    required_value,            *,  initial value
  //
  //  The default value is ignored, if not option_argument
  //  If no_argument, initial value is valid on if SO_SET, UNSET, COUNT
  //  If the variable has an address, then it must have an initial value

  switch (SO_OPTION_ARG(item)) {
    case SO_ARG_REQUIRED:      
      if (SO_VARIABLE_DEFAULT(item) != NULL) {
        fprintf(stderr, "%s: superfluous default value assigned\n", name);
        isError = true;
      }
      break;

    case SO_ARG_OPTIONAL:
      break;

    case SO_ARG_NONE:
      if (SO_VARIABLE_DEFAULT(item) != NULL) {
        fprintf(stderr, "%s: superfluous default value assigned\n", name);
        isError = true;
      }
      switch (SO_VARIABLE_TYPE(item)) {
        case SO_VAL_NULL:   // merge;
        case SO_VAL_COUNT:  // merge;
        case SO_VAL_SET:    // merge;
        case SO_VAL_UNSET:  break;
        default:
          fprintf(stderr, "%s: illegal value type to an option with no arguments\n", name);
          isError = true;
      }
      break;

    default:
      break;
  }
  if ((SO_VARIABLE_ADDRESS(item)) && (SO_VARIABLE_INIT(item) == NULL)){
    fprintf(stderr, "%s: corresponding variable must have an initial value\n", name);
    isError = true;
  }
  return isError;
}


static int validate_complements(option_t options[]) {
  option_t *item;
  option_t *root_item;

  // After all options are setup, validate that
  // Complements are setup correctly
  int i;
  int isError = false;

  for (i = 0; options[i].id != 0; i++) {
    /////////////////////
    // COMPLEMENT CONSTRAINTS:
    // If item is a complement
    // The root must exist
    // The root type must be SO_ARG_NONE
    // The root must have a variable record
    //   - if not, create it!
    // The root item must be a complement

    item = options+i; 

    if (! SO_IS_OPTION_COMPLEMENT(item)) continue;

    root_item = find_id(SO_OPTION_ROOT(item), options);
    if (root_item == NULL) {
      fprintf(stderr, "%s: must have a root option\n", item->name);
      isError = true;
      continue;
    }
    if (SO_OPTION_ARG(root_item) != SO_ARG_NONE){
      fprintf(stderr, "%s: complement of option must not have an associated argument.\n", root_item->name);
      isError = true;
    }

    if (SO_VARIABLE(root_item) == NULL) {
      SO_VARIABLE(root_item)            = malloc(sizeof(scanopt_variable_t));
      SO_VARIABLE(root_item)->id        = root_item->id;
      SO_VARIABLE(root_item)->type      = SO_FLAG;
      SO_VARIABLE(root_item)->initValue = "0";
    }

    if (! SO_IS_VARIABLE_FLAG(root_item)) {
      fprintf(stderr, "%s: complement of option must be defined as a flag.\n", root_item->name);
      isError = true;
    }
  }
  return isError;
}
 
