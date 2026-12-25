/** @file
  MyBifurInitPei.c - PCIe bifurcation table, chosen by board ID (one PEIM).

  REMEMBER: Board ID -> AddData -> GetData -> HOB

  GOAL   = what the block must do      THINK = answer before you type
  LOOKUP = search only when stuck      TRAP  = a real bug people hit
  CHECK  = how you know it is right

  Your INF will need: the PPI, table and HOB GUIDs, the memory-ready PPI,
  the board ID PCD, and one library class for each kind of call you make.
**/
#include <PiPei.h>
#include <Ppi/MemoryDiscovered.h>
#include <Library/PeimEntryPoint.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/DebugLib.h>
#include <Library/PeiServicesLib.h>
#include <Library/HobLib.h>
#include <Library/PcdLib.h>

// ===========================================================================
// PART 1 - DATA
// ===========================================================================

// 1.1 Includes
//     THINK: PiPei.h or PiDxe.h?


// 1.2 Bifurcation modes
//     GOAL : name each split: x16 | x8 x8 | x8 x4 x4 | x4 x4 x4 x4
//     CHECK: the lanes of every mode add up to 16
typedef enum _BIFUR_MODE {
  x16,
  x8x8,
  x8x4x4,
  x4x4x4x4
} BIFUR_MODE;

// 1.3 One table ROW
//     GOAL : "on WHICH socket, WHICH port, is split HOW?"
//     TRAP : fixed-width types only. No pointer, no UINTN. The row ends up in
//            a HOB, and PEI can be 32-bit while DXE is 64-bit.
typedef struct _BIFUR_HOB {
  UINTN       Socket;
  UINTN       Port;
  BIFUR_MODE  Bifurcation;
} BIFUR_HOB;

UINTN mBifurDataGuid = { 0x4e73d796, 0xd3f7, 0x4fe7, { 0xb8, 0x9b, 0xd4, 0x27, 0x98, 0x48, 0xe1, 0x8e }};
UINTN mBifurPpiGuid = { 0x5f57569b, 0xf8f9, 0x4801, { 0xa3, 0x45, 0x13, 0x5f, 0x40, 0x9e, 0x5c, 0x1b }};

// 1.4 Two board tables
//     Board A (ID 0, GPU server)       Board B (ID 1, storage server)
//       socket 0 port 0 -> x16           socket 0 port 0 -> x4 x4 x4 x4
//       socket 0 port 1 -> x8 x8         socket 0 port 1 -> x8 x8
//       socket 1 port 0 -> x16           socket 0 port 2 -> x4 x4 x4 x4
//                                        socket 1 port 0 -> x8 x4 x4
//     CHECK: work out both sizes in bytes by hand: rows x sizeof (row)
BIFUR_HOB mBifurBoardA[3] = {
  {0,   0,    x16       },
  {0,   1,    x8x8      },
  {1,   0,    x16       }
};

BIFUR_HOB mBifurBoardB[4] = {
  {0,   0,    x4x4x4x4  },
  {0,   1,    x8x8      },
  {0,   2,    x4x4x4x4  },
  {1,   0,    x8x4x4    }
};

// 1.5 The HOB payload
//     GOAL : row count first, then the rows
//     TRAP : HOB length is rounded UP to a multiple of 8, so the reader cannot
//            get the row count from the size. 3 rows x 3 bytes = 9 -> 16.


// ===========================================================================
// PART 2 - THE PPI
// ===========================================================================

// 2.1 Forward typedef, AddData type, GetData type, PPI struct
//     GOAL : AddData = "store this table under this GUID"
//            GetData = "give me the table under this GUID, and its size"
//     THINK: mark every argument IN or OUT. Does GetData return a pointer, or
//            fill the caller's buffer?
//     TRAP : EFIAPI, one word, no underscore
typedef struct _MY_BIFUR_PPI  MY_BIFUR_PPI;

typedef
EFI_STATUS
(EFIAPI *ADD_DATA)(
  IN MY_BIFUR_PPI   *This,
  IN UINTN          Key,
  IN VOID           *Data,
  IN UINTN          Size;
  );

typedef
EFI_STATUS
(EFIAPI* GET_DATA)(
  IN MY_BIFUR_PPI   *This,
  IN UINTN          Key,
  OUT VOID          **Data,
  OUT UINTN         *Size
  );

struct _MY_BIFUR_PPI {
  ADD_DATA  AddData;
  GET_DATA  GetData;
};

// 2.2 Private data struct
//     GOAL : signature, the PPI, its descriptor, and room for stored tables
//     THINK: each stored table needs a GUID, a size and the bytes
//     TRAP : store a COPY of the bytes, not a pointer. When real memory
//            arrives, PEI Core moves the heap, and it does not fix pointers
//            hidden inside your own struct.

#define TABLE_SIZE    64

typedef struct _MY_BIFUR_PRIVATE_DATA {
  UINTN         Signature;
  MY_BIFUR_PPI  *Ppi;
  VOID          **Data;
  UINTN         *Size;
  UINT8         Bytes[TABLE_SIZE];
} MY_BIFUR_PRIVATE_DATA;

// 2.3 Macro: This -> private data
//     LOOKUP: rg "define CR\(" MdePkg/Include
// #define GET_BIFUR_PPI_CR(Record, Type, Field)     \
//           (UINT8*)(Record) + offset_of(Type, Field)
#define Signature   Signature32("A", "B", "C", "D")

#define BIFUR_PRIVATE(This)               \
  CR(This, MY_BIFUR_PPI, Ppi, Signature)

// 2.4 AddData
//     GOAL : check input -> duplicate GUID? -> free entry? -> copy -> count it
//     THINK: which EFI_STATUS fits each failure?
//     TRAP : check the size BEFORE you copy
//     LOOKUP: uf CompareGuid, uf CopyMem
EFI_STATUS
EFIAPI
AddData(
  IN MY_BIFUR_PPI *This,
  IN UINTN        *Key,
  IN VOID         *Data,
  IN UINTN        Size
)
{
  EFI_STATUS Status;

  MY_BIFUR_PRIVATE_DATA* Private = BIFUR_PRIVATE(This);

  CopyGuid (&Private->Signature, Key);
  Private->Data = Data;
  Private->Size = Size;

  return Status;
}

// 2.5 GetData
//     GOAL : check input -> search -> found: data + size, or not found
//     THINK: loop over the used count or the maximum count?
EFI_STATUS
EFIAPI
GetData(
  IN MY_BIFUR_PPI *This,
  IN UINTN        *Key,
  OUT VOID        **Data,
  OUT UINTN       *Size
)
{
  EFI_STATUS Status;

  MY_BIFUR_PRIVATE_DATA* Private = BIFUR_PRIVATE(This);

  if (CompareGuid(&This->Signature, Key)){
    return EFI_NOT_FOUND;
  }

  *Data = Private->Data;
  *Size = Private->Size;

  return EFI_SUCCESS;
}

// ===========================================================================
// PART 3 - MEMORY READY
// ===========================================================================

// 3.1 The callback, FROM BLANK (three arguments, EFIAPI)
//     GOAL :
//       1. Print that you were called
//       2. Locate your PPI
//       3. GetData with the table GUID
//       4. Not found? Print it and return. Do not build an empty HOB.
//       5. Row count = size / sizeof (row)
//       6. Build the GUID HOB: row count, then the rows
//       7. Check the HOB was created, then print every row
//     TRAP : the HOB holds the data itself, never a pointer to it
//     LOOKUP: uf BuildGuidHob, uf BuildGuidDataHob
EFI_STATUS
EFIAPI
OnMemoryReady(
  IN PEI_SERVICES **PeiServices
)
{
  EFI_STATUS              Status;
  EFI_PEI_PPI_DESCRIPTOR  *Desc;
  MY_BIFUR_PRIVATE_DATA   *PrivateData;
  MY_BIFUR_PPI            *New;
  My_BIFUR_PPI            *BifurPpi;
  UINTN                   SizeBoardA;
  UINTN                   SizeBoardB;

  DEBUG ((DEBUG_INFO, "[MyBifurInitPkg] This is OnMemoryReady Peiservicenotifycallback for bifurinit\n"));

  PrivateData = MY_BIFUR_PRIVATE_DATA(New);

  Desc = AllocateZeroPool(sizeof(EFI_PEI_PPI_DESCRIPTOR));
  if (Desc == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  New->AddData = AddData;
  New->GetData = GetData;

  PrivateData->Signature = Signature;
  PrivateData->Data = mBifurBoardA;
  PrivateData->Size = SizeBoardA;

  Desc->Mode = EFI_PEI_REGISTER_PPI;
  Desc->Guid = mBiFurPpiGuid;
  Desc->Ppi = New;

  PeiServicesInstallPpi(Desc);

  Status = (*PeiServices)->LocatePpi(
    PeiServices, &mBifurPpiGuid, 0, NULL, &BifurPpi
  );
  if (EFI_STATUS(Status)) {
    DEBUG ((DEBUG_ERROR, [MyBifurInitPkg] "Something is wrong with the BifurPpi\n"));
    return Status;
  }

  SizeBoardA = sizeof(mBifurBoardA) / sizeof(mBifurBoardA[0]);
  SizeBoardB = sizeof(mBifurBoardB) / sizeof(mBifurBoardB[0]);

  Status = BifurPpi->AddData(BifurPpi, mBifurDataGuid, BifurBoardA, SizeBoardA);
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, [MyBifurInitPkg] "Failed to add data for bifur board A\n"));
    return Status;
  }

  // Lazy to add getdata

  return EFI_SUCCESS;
}

// 3.2 The notify descriptor
//     THINK: whose GUID goes here, yours or the memory-ready one?
//     LOOKUP: estruct EFI_PEI_NOTIFY_DESCRIPTOR
EFI_PEI_NOTIFY_DESCRIPTOR mNotify = {
  EFI_PEI_MEMORY_COMPLETED | EFI_PEI_MEMORY_TERMINATE,
  mBifurPpiGuid,
  &OnMemoryReady
};

// ===========================================================================
// PART 4 - ENTRY POINT
// ===========================================================================

// 4.1 Entry point
//     GOAL :
//       1. Allocate ZEROED private data, check for NULL
//       2. Fill the signature and the two function pointers
//       3. Fill the PPI descriptor, then install the PPI
//       4. Read the board ID from the PCD
//       5. Pick table A or B. Unknown ID? Print it and add nothing.
//       6. AddData THROUGH the PPI: GUID, table, size in BYTES
//       7. Register the notify
//       8. Check and print Status after every call
//     TRAP 1: PEI Core keeps your descriptor's ADDRESS. A local variable is
//             gone once you return.
//     TRAP 2: do not keep state in a writable global. It works in OVMF, but
//             on a real board early PEI code can run directly from flash.
//     TRAP 3: the notify is LAST for a reason. If memory is already there,
//             the callback runs immediately. What would GetData find if you
//             had not added the table yet?
//     LOOKUP: uf PeiServicesInstallPpi, uf PeiServicesNotifyPpi, uf PcdGet8
EFI_STATUS
EFIAPI
MyBifurInitPeiEntry(
  IN PEI_IMAGE_HANDLE ImageHandle,
  IN PEI_SYSTEM_TABLE **PeiTable
  )
{
  EFI_STATUS  Status;

  DEBUG ((DEBUG_INFO, "[MyBifurInitPkg] This is MyBifurInitPeiEntry\n"));

  PeiServicesNotifyPpi(mNotify);

  return EFI_SUCCESS;
}

// ===========================================================================
// DONE WHEN
//   PCD = 0 -> the callback prints board A's 3 rows
//   PCD = 1 -> the callback prints board B's 4 rows
//   PCD = 9 -> a clear "unknown board" line, no HOB, and it still boots
// ===========================================================================
