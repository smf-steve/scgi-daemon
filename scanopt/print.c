// Name: print.c
// Synopsis: A supporting file that contains routines to
//    print the usage (--help) of associated with the command
//    line
//
// Description:
//   The two external subroutines print out the options and the 
//   associated environment variables in a standard form.  The 
//   user can make a call to these routines as part of their 
//   (potiential) "print_usage" subroutine.
//
//   The format of the output is as shown below:
//
// Enhancements:
//   - print_text should print the text in a block
//   - need a routine to aid in the formating
//     - set tabs
//     - submit stuff to be printed using tabs (for alignment)
//     - translate tabs to the number of appropriate spaces
//   (* tabs are currently, add enough space to get to 8 characters)

// extern void scanopt_usage_options(scanopt_t instance);
//
// OPTIONS
//   // List of Primary Options
//   -s[arg], --long[=arg]                     (Default: val)
//     <description>
//       Initialization line
//       Associated Environment Variable
//
//     // List of Synonyms
//     -s[arg] --syn                       (Synonym of --long)
//       <description>
//       Associated Environment Variable
//
//    // List of Complements
//     -c[arg] --comp                   (Complement of --long)
//       <description>
//       Associated Environment Variable
//
//
// extern void scanopt_usage_envs(scanopt_t instance);
//
// ENVIRONMENT
//   // List of ENVs that don't have a primary option
//   ENV_OPT=[arg]                  (Default: value)
//     <description>
//       Initialization line
// 
//   // List of ENVs that have a primary option
//   ENV_ARG=arg               See --option above.
//   ENV_NONE=         See --primary above. (Complement)
//     <description>
// 





#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <assert.h>
#include <sys/errno.h>

#include <getopt.h>
#include "scanopt.h"
#include "scanopt_internal.h"

// External Subroutines
extern void scanopt_usage_options(scanopt_t instance);
extern void scanopt_usage_envs(scanopt_t instance);

// Static Subroutines
static void print_option(int indent, option_t *item, int type, char *format, char *tag, char *text);
static void print_option_header(int indent, option_t *item, int type, char *format, char *tag, char *text);
static void print_option_shortName(char *name, int type, char *format, void *next);
static void print_option_longName(char *name, int type, char *format, void *next);
static void print_option_envName(int indent, char *name, int type, char *format);

static void print_option_notable(char *tag, char *text);
static void print_option_text(int indent, char *text);
static void print_option_init(int indent, char *init, int type) ;
static void print_option_associated_env(int indent, char *name);



static void print_indent(int level);
static char *format_default(int type, char *format);
///////////////////////////////////////////////

extern void scanopt_usage_options(scanopt_t instance) {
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
    if (! SO_IS_ROOT(item)) continue;

    usage = item->usage;
    if (SO_USAGE(item) == NULL) continue;
    if (SO_IS_NAME_ENV(item)) continue;

    type  = SO_ARG(item);
    init  = SO_VARIABLE_INIT(item);

    format = format_default(SO_VARIABLE_TYPE(item), SO_USAGE_FORMAT(item));

    // At this point the following three things are defined:
    //   the type of the option: used the same for all options associated with the root
    //   the format of the option: used the same for all options associted with the root
    //   the initial value: not sure now, but is only presented with the root ...

    // Primary/Root Name
    next = item;

    // Print top-line 
    print_option(1, next, type, format, "Default:", SO_VARIABLE_DEFAULT(item));

    next = find_type(SO_SYN(item->id), item);
    while (next != NULL) {
      print_option(2, next, type, format, "Synonym of", SO_NAME(item));
      next = find_type(SO_SYN(item->id), next+1);
    }

    // Complements
    next = find_type(SO_COMP(item->id), item);
    while (next != NULL) {
      print_option(2, next, type, format, "Complement of", SO_NAME(item));
      next = find_type(SO_COMP(item->id), next+1);
    }
//    fprintf(stdout, "\n");
  }
  return;
}


extern void scanopt_usage_envs(scanopt_t instance) {
  option_t *item   = instance->options;
  char     *format = NULL;
  int      type;
  int      covered;
  int      indent = 1;

  fprintf(stdout, "ENVIRONMENT\n");

  // Process all of the envs that are NOT associated 
  // with a proper option: I.e., the NAME is == the envName
  item   = instance->options;
  for (; item->id != 0; item++) {
    if (!SO_IS_ROOT(item)) continue; 
    if (SO_NAME_ENV(item) == NULL) continue;
    if (!SO_IS_NAME_ENV(item)) continue;

    format = format_default(SO_VARIABLE_TYPE(item), SO_USAGE_FORMAT(item));
    type  = SO_ARG(item);

    // equiv of print_option but for an ENV
    print_option_envName(indent, SO_NAME_ENV(item), SO_TYPE(item), format);
    print_option_notable("Default:", SO_VARIABLE_DEFAULT(item));    
    fprintf(stdout, "\n");

    print_option_text(indent+1, SO_USAGE_TEXT(item));
    print_option_init(indent+2, SO_VARIABLE_INIT(item), type);
    fprintf(stdout, "\n");

  }

  // Now Process all of the envs that ARE associated 
  // with a proper option: I.e., the NAME is !== the envName
  item   = instance->options;
  for (; item->id != 0; item++) {
    if (SO_NAME_ENV(item) == NULL) continue;
    if (SO_IS_NAME_ENV(item)) continue;

    //ID, SYN(id), NULL, NULL, "env"   --> See --d
    //ID, COMP(id), NULL, NULL, "env"  --> See --d   (Complement)

    print_option_envName(indent, SO_NAME_ENV(item), SO_TYPE(item), format);  //  Env=<format>

    option_t *root = item;
    if (!SO_IS_ROOT(item)) {
      root = find_id(SO_ROOT(item), instance->options);
    }
    fprintf(stdout, "\t\tSee %s above.", SO_NAME(root));

    if (SO_IS_COMPLEMENT(item)) {
      fprintf(stdout, "  (Complement)\n");
      print_option_text(indent+1, SO_USAGE_TEXT(item));
    }
    fprintf(stdout, "\n");
  }
}

static void print_option(int indent, option_t *item, int type, char *format, char *tag, char *text){

  print_option_header(indent, item, type, format, tag, text);
  print_option_text(indent+1, SO_USAGE_TEXT(item));
  print_option_init(indent+2, SO_VARIABLE_INIT(item), type);
  print_option_associated_env(indent+2, SO_NAME_ENV(item));
  fprintf(stdout, "\n");

  return;
}


static void print_option_header(int indent, option_t *item, int type, char *format, char *tag, char *text){
  print_indent(indent);
  print_option_shortName(SO_NAME_SHORT(item), type, format, (void *) SO_NAME_LONG(item));
  print_option_longName(SO_NAME_LONG(item), type, format, (void *) NULL);      
  print_option_notable(tag, text);
  fprintf(stdout, "\n");
  return;
}



static void print_option_shortName(char *name, int type, char *format, void *next) {

  if (name == NULL) return;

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
  if (next != NULL) fprintf(stdout, ", ");

  return;
}

static void print_option_longName(char *name, int type, char *format, void *next) {

  if (name == NULL) return;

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
  if (next != NULL) fprintf(stdout, ", ");

  return;
}



static void print_option_envName(int indent, char *name, int type, char *format) {

  print_indent(indent);
  fprintf(stdout, "%s=", name);
  switch(type) {
    case SO_ARG_NONE: break;

    case SO_ARG_OPTIONAL:
      fprintf(stdout, "[%s]", format);
      break;

    case SO_ARG_REQUIRED:
      fprintf(stdout, "%s", format);
      break;
  }
  return;
}

static void print_option_notable(char *tag, char *text){
  if(text == NULL) return;

  fprintf(stdout, "\t\t(%s %s)", tag, text);
  return;
}

static void print_option_text(int indent, char *text){
  // COLUMNS=80
  // set max to be .75% --> 60

  if (text == NULL) return;

  print_indent(indent);
  fprintf(stdout, "%s\n", text);
}


static void print_option_init(int indent, char *init, int type) {
  if (init == NULL) return;

  switch (type)  {
    case SO_VAL_NULL:
    case SO_VAL_ARRAY:
    case SO_VAL_SET:
      break;

    case SO_VAL_UNSET:
      print_indent(indent);
      fprintf(stdout, "NFlag initialized to: set\n");
      break;

    case SO_VAL_COUNT:
      print_indent(indent);
      fprintf(stdout, "Counter initialized to: %s)\n", init);
      break;

    default:
      print_indent(indent);
      fprintf(stdout, "Initialized to: %s\n", init);
      break;
  }
  return;
}


static void print_option_associated_env(int indent, char *name) {
  if (name == NULL) return;

  print_indent(indent);
  fprintf(stdout, "Environment Variable: %s\n", name);
  return;
}


static char *format_default(int type, char *format) {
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


static void print_indent(int level) {
  for (int i=0; i < level; i++) fprintf(stdout, "  ");
    return;
}