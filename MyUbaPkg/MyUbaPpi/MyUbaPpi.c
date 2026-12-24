#include <PiPei.h>
#include <Ppi/MemoryDiscovered.h>
#include <Library/PeimEntryPoint.h>
#include <Library/DebugLib.h>
#include <Library/PeiServicesLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>


typedef struct {
    UINT8   Pad;
    UINT8   Mode;
    UINT8   Dir;
    UINT8   Out;
} MY_GPIO_ROW;

CONST MY_GPIO_ROW mGpioTable[] = {
    { 2, 0, 2, 1 },
    { 5, 0, 1, 0 },
};

EFI_GUID mMyUbaPpiGuid    = { 0x91d3f05c, 0x4e27, 0x4a6b, { 0xa3, 0x58, 0x7c, 0x0b, 0x2f, 0xd9, 0x16, 0x14 }};
EFI_GUID mGpioInitDataKey = { 0x2c9e61a7, 0x35d4, 0x4b8a, { 0x8f, 0x02, 0x1d, 0x6a, 0xb4, 0x97, 0xe3, 0x13 }};


typedef struct _MY_UBA_PPI MY_UBA_PPI;

typedef
EFI_STATUS
(EFIAPI *MY_ADD_DATA)(
    IN MY_UBA_PPI       *This,
    IN CONST EFI_GUID   *Key,
    IN CONST VOID       *Data,
    IN UINTN            Size
    );

typedef
EFI_STATUS
(EFIAPI *MY_GET_DATA)(
    IN MY_UBA_PPI       *This,
    IN CONST EFI_GUID   *Key,
    OUT CONST VOID      **Data,
    OUT UINTN           *Size
    );

struct _MY_UBA_PPI {
    MY_ADD_DATA     AddData;
    MY_GET_DATA     GetData;
    EFI_GUID        Key;
    CONST VOID      *Data;
    UINTN           Size;
};


EFI_STATUS
EFIAPI
MyAddData(
    IN MY_UBA_PPI       *This,
    IN CONST EFI_GUID   *Key,
    IN CONST VOID       *Data,
    IN UINTN            Size
    )
{
    CopyGuid (&This->Key, Key);
    This->Data = Data;
    This->Size = Size;

    return EFI_SUCCESS;
}


EFI_STATUS
EFIAPI
MyGetData(
    IN MY_UBA_PPI       *This,
    IN CONST EFI_GUID   *Key,
    OUT CONST VOID      **Data,
    OUT UINTN           *Size
    )
{
    if (!CompareGuid (&This->Key, Key)) {
        return EFI_NOT_FOUND;
    }

    *Data = This->Data;
    *Size = This->Size;

    return EFI_SUCCESS;
}


EFI_STATUS
EFIAPI
OnMemoryReady(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *Ppi
    )
{
    EFI_STATUS              Status;
    MY_UBA_PPI              *New;
    EFI_PEI_PPI_DESCRIPTOR  *Desc;
    MY_UBA_PPI              *Uba;
    CONST MY_GPIO_ROW       *Row;
    UINTN                   Size;
    UINTN                   Rows;
    UINTN                   Index;

    DEBUG ((DEBUG_INFO, "[MyUbaPpiPkg] Memory Initialization finished\n"));

    Desc = AllocateZeroPool (sizeof (EFI_PEI_PPI_DESCRIPTOR));
    New  = AllocateZeroPool (sizeof (MY_UBA_PPI));

    if ((Desc == NULL) || (New == NULL)) {
        return EFI_OUT_OF_RESOURCES;
    }

    New->AddData = MyAddData;
    New->GetData = MyGetData;

    Desc->Flags = EFI_PEI_PPI_DESCRIPTOR_PPI | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST;
    Desc->Guid  = &mMyUbaPpiGuid;
    Desc->Ppi   = New;

    Status = PeiServicesInstallPpi (Desc);
    if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "[MyUbaPpiPkg] Install failed - %r\n", Status));
        return Status;
    }

    Status = PeiServicesLocatePpi (&mMyUbaPpiGuid, 0, NULL, (VOID **)&Uba);
    if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "[MyUbaPpiPkg] Locate failed - %r\n", Status));
        return Status;
    }

    Status = Uba->AddData (Uba, &mGpioInitDataKey, mGpioTable, sizeof (mGpioTable));
    DEBUG ((DEBUG_INFO, "[MyUbaPpiPkg] AddData - %r\n", Status));

    Size = 0;
    Status = Uba->GetData (Uba, &mGpioInitDataKey, (CONST VOID **)&Row, &Size);
    if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "[MyUbaPpiPkg] GetData failed - %r\n", Status));
        return Status;
    }

    Rows = Size / sizeof (Row[0]);
    DEBUG ((DEBUG_INFO, "[MyUbaPpiPkg] GetData - %r, rows=%u\n", Status, (UINT32)Rows));

    for (Index = 0; Index < Rows; Index++) {
        DEBUG ((DEBUG_INFO, "[MyUbaPpiPkg] Pad%u Mode=%u Dir=%u Out=%u\n",
            Row[Index].Pad, Row[Index].Mode, Row[Index].Dir, Row[Index].Out));
    }

    return EFI_SUCCESS;
}


EFI_PEI_NOTIFY_DESCRIPTOR mNotify = {
    EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST,
    &gEfiPeiMemoryDiscoveredPpiGuid,
    OnMemoryReady
};


EFI_STATUS
EFIAPI
MyUbaPpiEntry(
    IN          EFI_PEI_FILE_HANDLE FileHandle,
    IN CONST    EFI_PEI_SERVICES    **PeiServices
    )
{
    EFI_STATUS Status;

    DEBUG ((DEBUG_INFO, "[MyUbaPpiPkg] Test first time on the pei phase module\n"));

    Status = PeiServicesNotifyPpi (&mNotify);
    if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "[MyUbaPpiPkg] Failed to set notify - %r\n", Status));
        return Status;
    }

    DEBUG ((DEBUG_INFO, "[MyUbaPpiPkg] OnMemoryReady Registered\n"));

    return EFI_SUCCESS;
}