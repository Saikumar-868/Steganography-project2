#ifndef TYPES_H
#define TYPES_H

// defined datatypes 
typedef unsigned int uint;

typedef enum// Status will be return type 
{
    e_success,
    e_failure
} Status;

typedef enum
{
    e_encode,
    e_decode,
    e_unsupported
} OperationType;

#endif
