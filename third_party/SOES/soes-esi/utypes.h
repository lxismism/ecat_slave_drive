#ifndef __UTYPES_H__
#define __UTYPES_H__

#include "cc.h"
#include <stdint.h>

/* Object dictionary storage */

typedef struct
{
   /* Identity */

   uint32_t serial;
   uint32_t rxcounter;
   uint32_t txcounter;

   /* Inputs */



   /* Outputs */

   /* Parameters */


} _Objects;

extern _Objects Obj;

#endif /* __UTYPES_H__ */
