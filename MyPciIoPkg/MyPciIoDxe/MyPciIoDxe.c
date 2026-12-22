#include <Uefi.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/DebugLib.h>
#include <Guid/EventGroup.h>
#include <Protocol/PciIo.h>
#include <IndustryStandard/Pci22.h>
#include <IndustryStandard/Pci30.h>
#include <IndustryStandard/PciExpress21.h>

EFI_EVENT mTestEvent;

#define TEST_PCIIO_NVME_VENDOR_ID 0x144D
#define TEST_PCIIO_NVME_DEVICE_ID 0xA80A

// >>>>>>>>>>> HELPER >>>>>>>>>>>>>>>>>
typedef struct _AER_FORM {
  UINTN       Bit;
  CONST CHAR8 *Name;
} AER_FORM;

AER_FORM UncorrectedError[] = {
  {14,  "Completion Error"},
  {5,   "Surprise Down"},
  {18,  "Malformed TLP"},
  {12,  "Poisoned TLP"},
  {20,  "Unsupported Request"}
};

AER_FORM CorrectedError[] = {
  {0,   "Received Error"},
  {6,   "Bad TLP"},
  {7,   "Bad DLLP"},
  {12,  "Replay Timer Timeout"}
};

STATIC
VOID
PrintAerResult(
  IN CHAR8    *Group,
  IN AER_FORM *AerForm,
  IN UINTN    Count,
  IN UINT32   AerStatus,
  IN UINT32   AerMask,
  IN UINT32   AerSeverity 
  )
{
  // UINTN Count = sizeof(*AerForm) / sizeof(AER_FORM);
  UINTN Num;
  UINTN StaBit;
  UINTN MskBit;
  UINTN SevBit;

  for (Num = 0; Num < Count; Num++) {
    StaBit = (AerStatus >> AerForm[Num].Bit) & 1u;
    MskBit = (AerMask >> AerForm[Num].Bit) & 1u;

    if ((StaBit & MskBit) == 0u) {
      // Filter and bypass the severity
      continue;
    }

    SevBit = (AerSeverity >> AerForm[Num].Bit) & 1u;

    DEBUG ((
      DEBUG_INFO,
      "[TestPciIoDxe] AER %a bit %d: %a%a%a\n",
      Group,
      AerForm[Num].Bit,
      AerForm[Num].Name,
      (SevBit != 0) ? " (Fatal)"  : "",
      (MskBit != 0) ? " (Masked)" : ""
      ));
  }
}
// >>>>>>>>>>> HELPER >>>>>>>>>>>>>>>>>

EFI_STATUS
FindPcieExtCap(
  IN EFI_PCI_IO_PROTOCOL  *PciIo,
  IN UINT16               CapId,
  OUT UINT16              *CapOffset
  )
{
  EFI_STATUS  Status;

  UINT16  CapPtr;
  UINTN   Guard;

  UINT32  FirstExtCapRead;

  // Guard = 0;

  if (PciIo == NULL) {
    DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] PciIo is null\n"));
    return EFI_INVALID_PARAMETER;
  }

  // First extended capability pointer should be 0x100
  CapPtr = 0x100;

  for (Guard = 0; (CapPtr >= 0x100) && (Guard < 960); Guard++) {
    Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint32, CapPtr, 1, &FirstExtCapRead);
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Failed to read the first extended capability value\n"));
      return EFI_NOT_FOUND;
    }

    if ((FirstExtCapRead & 0xFFFF) == CapId) {
      *CapOffset = CapPtr;
      return EFI_SUCCESS;
    }
    CapPtr = (UINT16)((FirstExtCapRead >> 20) & 0xFFC);
  }

  return EFI_NOT_FOUND;
}

EFI_STATUS
FindPcieCap(
  IN EFI_PCI_IO_PROTOCOL  *PciIo,
  IN UINT16               TargetCapId,
  OUT UINT16              *CapOffset
  )
{
  EFI_STATUS  Status;
  UINT8       CapPtr;
  UINT8       CapId;
  UINTN       Guard;


  if (PciIo == NULL) {
    DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] PciIo is null\n"));
    return EFI_INVALID_PARAMETER;
  }

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint8, PCI_CAPBILITY_POINTER_OFFSET, 1, &CapPtr);
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Cap pointer does not exist\n"));
    return EFI_NOT_FOUND;
  }

  CapPtr &= 0xFC;

  for (Guard = 0; (CapPtr >= 0x40) && (Guard < 48); Guard++) {
    Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint8, CapPtr, 1, &CapId);
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] CapId is not found\n"));
      return EFI_NOT_FOUND;
    }

    if (CapId == TargetCapId) {
      DEBUG ((DEBUG_INFO, "[TestPciIoDxe] CapId matched with TargetCapId\n"));
      *CapOffset = CapPtr;
      return EFI_SUCCESS;
    }

    Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint8, CapPtr + 0x01, 1, &CapPtr);
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Next cap pointer is not found\n"));
      return EFI_NOT_FOUND;
    }

    CapPtr &= 0xFC;
  }

  return EFI_NOT_FOUND;
}

EFI_STATUS
PcieWalkAndStatusPrint(
  IN EFI_PCI_IO_PROTOCOL  *PciIo
  )
{
  EFI_STATUS Status;
  UINT16    PciStatus;
  UINT32    LinkCap;
  UINT16    PcieCapOffset;

  PCI_REG_PCIE_LINK_CAPABILITY  *PciLinkCap;

  if (PciIo == NULL) {
    DEBUG ((DEBUG_ERROR, "Invalid PciIo parameter\n"));
    return EFI_INVALID_PARAMETER;
  }

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint16, PCI_PRIMARY_STATUS_OFFSET, 1, &PciStatus);
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Failed to read the PciStatus\n"));
    return EFI_NOT_FOUND;
  }

  Status = FindPcieCap(PciIo, EFI_PCI_CAPABILITY_ID_PCIEXP, &PcieCapOffset);
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[TestPciToDxe] Not able to find the pcie capability offset\n"));
    return EFI_NOT_FOUND;
  }

  // Get the Link Capability
  Status = PciIo->Pci.Read(
    PciIo, EfiPciIoWidthUint32,
    PcieCapOffset + OFFSET_OF(PCI_CAPABILITY_PCIEXP, LinkCapability),
    1, &LinkCap
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[TestPciToDxe]: Failed to get the Link Capability\n"));
    return EFI_NOT_FOUND;
  }

  PciLinkCap = (PCI_REG_PCIE_LINK_CAPABILITY*)&LinkCap;

  DEBUG ((DEBUG_INFO, "[TestPciToDxe]: >>>>>>>>>> IMPORTANT CHECK >>>>>>>>>>\n"));
  DEBUG ((DEBUG_INFO, "[TestPciToDxe]: Check MaxLinkSpeed: 0x%08X and MaxLinkWidth: 0x%08X\n",
    PciLinkCap->Bits.MaxLinkSpeed, PciLinkCap->Bits.MaxLinkWidth));
  DEBUG ((DEBUG_INFO, "[TestPciToDxe]: >>>>>>>>>> IMPORTANT CHECK >>>>>>>>>>\n"));

  return EFI_SUCCESS;
}

VOID
EFIAPI
OnPciIoInspected(
  IN EFI_EVENT Event,
  IN VOID*     Context
  )
{
  EFI_STATUS  Status;
  EFI_HANDLE  *Handles;
  UINTN       HandlesCount;

  EFI_PCI_IO_PROTOCOL *PciIo;
  EFI_PCI_IO_PROTOCOL *NvmePciIo = NULL;

  UINT16  AerCapOffset;

  UINT16   PciVidDid[2];
  UINT32   AerRegs[5];   

  HandlesCount = 0;

  gBS->CloseEvent (Event);

  DEBUG ((DEBUG_INFO, "[TestPciIoDxe] OnPciIoInspected check!\n"));

  Status = gBS->LocateHandleBuffer(
    ByProtocol, &gEfiPciIoProtocolGuid, NULL, &HandlesCount, &Handles
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] No PciIoProtocol Handles Found\n"));
    return;
  }

  for (UINTN it = 0; it < HandlesCount; it++) {
    Status = gBS->HandleProtocol(Handles[it], &gEfiPciIoProtocolGuid, (VOID*)&PciIo);
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] No PciIoProtocol Found\n"));
      continue;
    }

    Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint16, PCI_VENDOR_ID_OFFSET, 2, &PciVidDid);
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Failed to read the vendor and device id\n"));
      continue;
    }

    if ((PciVidDid[0] == TEST_PCIIO_NVME_VENDOR_ID) && (PciVidDid[1] == TEST_PCIIO_NVME_DEVICE_ID)) {
      DEBUG ((DEBUG_INFO, "[TestPciIoDxe] The targeted nvme vendor and device id found\n"));
      NvmePciIo = PciIo;
      break;
    }
  }

  if (NvmePciIo == NULL) {
    DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] The NvmePciIo is not found\n"));
    return;
  }

  Status = PcieWalkAndStatusPrint(NvmePciIo);
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Failed to get pcie capability\n"));
    return;
  }
  Status = FindPcieExtCap(NvmePciIo,
    PCI_EXPRESS_EXTENDED_CAPABILITY_ADVANCED_ERROR_REPORTING_ID, &AerCapOffset);
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Failed to find the advanced error reporting id\n"));
    return;
  }

  Status = NvmePciIo->Pci.Read(NvmePciIo, EfiPciIoWidthUint32, AerCapOffset + 0x04, 5, AerRegs);
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Failed to read the aer registers value\n"));
    return;
  }

  PrintAerResult(
    "Uncorrected Error", UncorrectedError, sizeof(UncorrectedError) / sizeof(UncorrectedError[0]),
    AerRegs[0], AerRegs[1], AerRegs[2]
    );
  PrintAerResult(
    "Corrected Error", CorrectedError, sizeof(CorrectedError) / sizeof(CorrectedError[0]),
    AerRegs[3], AerRegs[4], 0
    );
}

EFI_STATUS
EFIAPI
TestPciIoDxeEntryPoint(
  IN EFI_HANDLE       ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable
  )
{
  EFI_STATUS Status;

  DEBUG ((DEBUG_INFO, "[TestPciIoDxe] This is TestPciIoDxe Module & Entry Point\n"));

  Status = gBS->CreateEventEx(
    EVT_NOTIFY_SIGNAL, TPL_CALLBACK, OnPciIoInspected, NULL, &gEfiEventReadyToBootGuid, &mTestEvent
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Failed to create Event\n"));
    return EFI_SUCCESS;
  }

  // DEBUG ((DEBUG_INFO, "[TestPciIoDxe] Before Signal Event\n"));
  // gBS->SignalEvent(mTestEvent);
  // DEBUG ((DEBUG_INFO, "[TestPciIoDxe] After Signal Event\n"));

  return EFI_SUCCESS;
}