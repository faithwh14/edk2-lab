#ifndef MyBootCountDxe_H_
#define MyBootCountDxe

#include <Uefi.h>

typedef struct _MyCountData MyCountData;

const CHAR* CountVar = L"MyCountVar";

struct _MyCountData {
    INT16   Count;
    INT8    Enable;
};


#endif  // MyBootCountDxe_H_
