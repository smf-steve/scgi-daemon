// Name: validate.c
// Synopsis: A support file that contains routines to
//    validate the data structures provided by the user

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


// Subroutines to validate user tables
extern int assign_canonical_name(option_t *item, scanopt_names_t *names);

extern int validate_id(char *name, scanopt_names_t names[]);

extern int validate_names(char *name, option_t *item);
extern int validate_variable(char *name, option_t *item);
extern int validate_argument(char *name, option_t *item);

extern int validate_complements(option_t options[]);

//////////////////////////////////////
//  Validation Checks

extern int assign_canonical_name(option_t *item, scanopt_names_t *names) {
  // Priority to assign Canonical Name is as follows:
  //    longName, shortName, envName, (error) "Option #{id}"
   
  if (names->longName != NULL) {
    sprintf(item->name, "--%s", names->longName);
    return false;
  }
  if (names->shortName != NULL) {
    sprintf(item->name, "-%s", names->shortName);
    return false;
  }
  if (names->envName != NULL) {
    sprintf(item->name, "%s", names->envName);
    return false;
  }

  snprintf(item->name, 20, "Option #%d", item->id);
  fprintf(stderr, "%s: needs a name\n", item->name);
  return true;
}


extern int validate_id(char *name, scanopt_names_t names[]) {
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

extern int validate_names(char *name, option_t *item) {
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
  switch (SO_KIND(item)) {
    case SO_TYPE_SYN:
    case SO_TYPE_COMP:
      break;

    case SO_TYPE_BASIC:
      switch(SO_ARG(item)) {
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


extern int validate_variable(char *name, option_t *item) {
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

  if (!SO_IS_BASIC(item)) {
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

extern int validate_argument(char *name, option_t *item) {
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

  switch (SO_ARG(item)) {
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


extern int validate_complements(option_t options[]) {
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

    if (! SO_IS_COMPLEMENT(item)) continue;

    root_item = find_id(SO_ROOT(item), options);
    if (root_item == NULL) {
      fprintf(stderr, "%s: must have a root option\n", item->name);
      isError = true;
      continue;
    }
    if (SO_ARG(root_item) != SO_ARG_NONE){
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
 
