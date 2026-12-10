#ifndef MyBootCountDxe_H_
#define MyBootCountDxe_H_

#include <Uefi.h>

typedef struct _MyCountData MyCountData;

// const CHAR* CountVar = L"MyCountVar";
#define MY_BOOT_COUNT_VAR_NAME   L"MyBootCount"

#pragma pack(1)
struct _MyCountData {
    UINT32   Count;
    BOOLEAN Enable;
};
#pragma pack()

#endif  // MyBootCountDxe_H_
