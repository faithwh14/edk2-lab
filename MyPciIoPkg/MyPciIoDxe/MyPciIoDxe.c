#include <Uefi.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/DebugLib.h>
#include <IndustryStandard/Pci.h>
// #include <Guid/GlobalVariable.h>
#include <Protocol/PciIo.h>
#include <IndustryStandard/Pci22.h>
#include <IndustryStandard/Pci30.h>

EFI_EVENT mTestEvent;

#define TEST_PCIIO_NVME_VENDOR_ID 0x144D
#define TEST_PCIIO_NVME_DEVICE_ID 0xA80A

VOID
PcieWalkAndStatusPrint(
  IN EFI_PCI_IO_PROTOCOL  *PciIo
  )
{
  EFI_STATUS Status;

  UINT16  PciStatus;
  UINT8   CapId;
  UINT32  LinkCap;

  UINT8   CapPtr;
  UINT8   PcieCapOffset;

  UINTN   Guard;

  PCI_REG_PCIE_LINK_CAPABILITY  *PciLinkCap;

  if (PciIo == NULL) {
    DEBUG ((DEBUG_ERROR, "Invalid PciIo parameter\n"));
    return;
  }

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint16, PCI_PRIMARY_STATUS_OFFSET, 1, &PciStatus);
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Failed to read the PciStatus\n"));
    return;
  }

  if ((PciStatus & EFI_PCI_STATUS_CAPABILITY) == 0x00) {
    DEBUG ((DEBUG_INFO, "[TestPciIoDxe] The pcie status capability does not exist\n"));
    return;
  }

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint8, PCI_CAPBILITY_POINTER_OFFSET, 1, &CapPtr);
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Failed to read the cap id from 0x34\n"));
    return;
  }

  CapPtr &= 0xFC;

  for (Guard = 0; (CapPtr >= 0x40) || (Guard > 48); Guard++) {
    Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint8, CapPtr, 1, &CapId);
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Failed to get the capid \n"));
      return;
    }
    if (CapId == EFI_PCI_CAPABILITY_ID_PCIEXP) {
      PcieCapOffset = CapPtr;
      break;
    }

    Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint8, CapPtr + 1, 1, &CapPtr);
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Failed to get the next cap pointer\n"));
      return;
    }

    CapPtr &= 0xFC;
  }

  // Get the Link Capability
  Status = PciIo->Pci.Read(
    PciIo, EfiPciIoWidthUint32,
    PcieCapOffset + OFFSET_OF(PCI_CAPABILITY_PCIEXP, LinkCapability),
    1, &LinkCap
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[TestPciToDxe]: Failed to get the Link Capability\n"));
    return;
  }

  PciLinkCap = (PCI_REG_PCIE_LINK_CAPABILITY*)&LinkCap;

  DEBUG ((DEBUG_INFO, "[TestPciToDxe]: >>>>>>>>>> IMPORTANT CHECK >>>>>>>>>>\n"));
  DEBUG ((DEBUG_INFO, "[TestPciToDxe]: Check MaxLinkSpeed: 0x%08X and MaxLinkWidth: 0x%08X\n",
    PciLinkCap->Bits.MaxLinkSpeed, PciLinkCap->Bits.MaxLinkWidth));
  DEBUG ((DEBUG_INFO, "[TestPciToDxe]: >>>>>>>>>> IMPORTANT CHECK >>>>>>>>>>\n"));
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

  UINT8  PciVidDid[2];

  HandlesCount = 0;

  DEBUG ((DEBUG_INFO, "[TestPciIoDxe] OnPciIoInspected check!\n"));

  Status = gBS->LocateHandleBuffer(
    ByProtocol, &gEfiPciIoProtocolGuid, NULL, &HandlesCount, &Handles
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] No PciIoProtocol Handles Found\n"));
    return;
  }

  for (int it = 0; it < HandlesCount; it++) {
    Status = gBS->HandleProtocol(Handles[it], &gEfiPciIoProtocolGuid, (VOID*)&PciIo);
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] No PciIoProtocol Found\n"));
      continue;
    }

    Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint8, PCI_VENDOR_ID_OFFSET, 2, &PciVidDid);
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Failed to read the vendor and device id\n"));
      continue;
    }

    if ((PciVidDid[0] == TEST_PCIIO_NVME_VENDOR_ID) && (PciVidDid[1] == TEST_PCIIO_NVME_DEVICE_ID)) {
      DEBUG ((DEBUG_INFO, "[TestPciIoDxe] The targeted nvme vendor and device id found\n"));
      break;
    }
  }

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

  Status = gBS->CreateEvent(
    EVT_NOTIFY_SIGNAL, TPL_CALLBACK, OnPciIoInspected, NULL, &mTestEvent
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[TestPciIoDxe] Failed to create Event\n"));
    return EFI_SUCCESS;
  }

  DEBUG ((DEBUG_INFO, "[TestPciIoDxe] Before Signal Event\n"));
  gBS->SignalEvent(mTestEvent);
  DEBUG ((DEBUG_INFO, "[TestPciIoDxe] After Signal Event\n"));

  return EFI_SUCCESS;
}
