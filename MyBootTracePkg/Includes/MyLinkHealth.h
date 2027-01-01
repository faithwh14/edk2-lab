#ifndef MY_LINK_HEALTH_H_
#define MY_LINK_HEALTH_H_

#include <Uefi.h>
#include <Library/DebugLib.h>

// #define CR(Record, Target, Field)   \
//   ((Target*)((UINT8*)(Record) - OFFSET_OF(Target, Field)))

typedef struct _MY_LINK_HEALTH_PROTOCOL MY_LINK_HEALTH_PROTOCOL;

typedef EFI_STATUS (EFIAPI *GET_CAP)(
  IN MY_LINK_HEALTH_PROTOCOL *This,
  OUT UINT16              *Width,
  OUT UINT16              *Speed
  );

typedef EFI_STATUS (EFIAPI *GET_STA)(
  IN MY_LINK_HEALTH_PROTOCOL *This,
  OUT UINT16              *Width,
  OUT UINT16              *Speed
  );

struct _MY_LINK_HEALTH_PROTOCOL {
  GET_CAP GetCap;
  GET_STA GetSta;
};

typedef struct _MY_LINK_HEALTH_PRIVATE_DATA {
  UINT32                  Signature;
  EFI_PCI_IO_PROTOCOL     *PciIo;
  UINT8                   CapPtr;
  UINT16                  CapWidth;
  UINT16                  CapSpeed;
  MY_LINK_HEALTH_PROTOCOL Proto;
} MY_LINK_HEALTH_PRIVATE_DATA;

// #define LINK_HEALTH_CR(Record, Signature)  \
//   (CR((Record), MY_LINK_HEALTH_PRIVATE_DATA, Proto)->Signature == Signature) \
//   ? CR((Record), MY_LINK_HEALTH_PRIVATE_DATA, Proto) : NULL

#define MY_LINK_SIGNATURE   SIGNATURE_32 ('A', 'B', 'C', 'D')

#define LINK_HEALTH_CR(Record) \
  CR(Record, MY_LINK_HEALTH_PRIVATE_DATA, Proto, MY_LINK_SIGNATURE)

extern EFI_GUID gEfiMyLinkHealthProtocolGuid;


#endif  // MY_LINK_HEALTH_H_
