#ifndef MY_LINK_HEALTH_H_
#define MY_LINK_HEALTH_H_

#include <Uefi.h>

#define CR(Record, Target, Field)   \
  ((Target*)((UINT8*)(Record) - OFFSET_OF(Target, Field)))

typedef struct _MY_LINK_HEALTH_PROTOCOL MY_LINK_HEALTH_PROTOCOL;

typedef EFI_STATUS (*GET_CAP)(
  MY_LINK_HEALTH_PROTOCOL *This,
  OUT UINT16              *Width,
  OUT UINT16              *Speed
  );

typedef EFI_STATUS (*GET_STA)(
  MY_LINK_HEALTH_PROTOCOL *This,
  OUT UINT16              *Width,
  OUT UINT16              *Speed
  );

typedef EFI_STATUS (*SET_CAP)(
  MY_LINK_HEALTH_PROTOCOL *This,
  IN UINT16              Width,
  IN UINT16              Speed
  );

typedef EFI_STATUS (*GET_STA)(
  MY_LINK_HEALTH_PROTOCOL *This,
  IN UINT16               Width,
  IN UINT16               Speed
  );

struct MY_LINK_HEALTH_PROTOCOL {
  GET_CAP GetCap;
  GET_STA GetSta;
  SET_CAP SetCap;
  SET_STA SetCap;
};

typedef struct _MY_LINK_HEALTH_PRIVATE_DATA {
  UINT16                  CapWidth;
  UINT16                  CapSpeed;
  UINT16                  StaWidth;
  UINT16                  StaSpeed;
  MY_LINK_HEALTH_PROTOCOL Proto;
} MY_LINK_HEALTH_PRIVATE_DATA;

#define LINK_HEALTH_CR(Record)  \
  CR((Record), MY_LINK_HEALTH_PRIVATE_DATA, Proto)

#endif  // MY_LINK_HEALTH_H_
