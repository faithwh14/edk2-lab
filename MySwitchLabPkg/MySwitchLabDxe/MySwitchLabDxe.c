#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/UefiBootServicesTableLib.h>

#define BIT(n)              (1u << (n))

#define PCI_VID_OFF         0x00
#define PCI_DID_OFF         0x02
#define PCI_COMMAND_OFF     0x04
#define PCI_STATUS_OFF      0x06
#define PCI_HDR_TYPE_OFF    0x0E
#define PCI_CAP_OFF         0x34

#define PCI_PCIE_CAP_ID     0x10

#define PCI_HDR_BRIDGE_TYPE     0x00
#define PCI_HDR_EP_TYPE         0x01

#define PCI_ROOTPORT_TYPE   0x04
#define PCI_UPSTREAM_TYPE   0x05
#define PCI_DOWNSTREAM_TYPE 0x06


typedef struct _ROOT_ROW {
    UINT8   RootDevice;
    UINT8   RootFunction;
} ROOT_ROW;

typedef struct _RECORD {
    UINT16      VendorId;
    UINT16      DeviceId;
    UINTN       Seg, Bus, Dev, Func;
    ROOT_ROW    RootRow;
} RECORD;

typedef struct _SILK_NAME {
    UINTN   Slot;
    CHAR8   *LocString;
    RECORD  *Record OPTIONAL;
} SILK_NAME;

SILK_NAME mBoardA_SilkName = { 0x10, "GPU0", NULL};
SILK_NAME mBoardB_SilkName = { 0x20, "GPU1", NULL};

EFI_EVENT   mMyProtocolEvent;
VOID*       mReg;
EFI_EVENT   mMyIPMISendEvent;

UINT16
PcieCapWalk(
    EFI_PCI_IO_PROTOCOL* PciIo
    )
{
    // Verify the status
    EFI_STATUS  Status;
    UINT16      PciStatus;
    UINT8       CapId;
    UINT8       CapIdReg;
    UINT8       NextCapId;
    UINTN       WalkCount;

    WalkCount = 0;

    Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint16, PCI_STATUS_OFF, 1, &PciStatus);
    if (EFI_ERROR(Status)) {
        goto Exit;  // Not sure return what value
    }

    if ((StatusReg & BIT(4)) == 0) {
        DEBUG ((DEBUG_ERROR, "There is no pcie capabilities found\n"));
        goto Exit;
    }

    Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint8, PCI_CAP_OFF, 1, &CapId);
    if (EFI_ERROR(Status)) {
        goto Exit;  // Not sure return what value
    }

    NextCapId = CapId;

    // Not sure this logic is correct as the capId = nextcapid run after capid check
    for (; (CapId != 0x00) || (WalkCount < 48); CapId = NextCapId) {
        Status = PciIo->Pci.Read(PciIo, gEfiPciIoWidthUint8, CapId, 1, &CapIdReg);
        if (EFI_ERROR(Status)) {
            goto Exit;
        }

        if ((CapIdReg & 0xFC) == PCI_PCIE_CAP_ID) {
            return CapIdReg;
        }

        // NextCapId = *(&CapIdReg + 1);
        // Continue tomorrow
    }

Exit:
    return 0xFFFF;
}


VOID
InspectHandle(
    EFI_Handle  *Handle
    )
{
  EFI_STATUS          Status;
  EFI_PCI_IO_PROTOCOL *PciIo;

  UINT8   HdrTypeReg;
  UINT16  StatusReg;

  UINT16  PcieCapReg;
  // UINTN   BirdgeCheck;
  UINT8   PortType;

  Status = gBS->HandleProtocol(
      Handle, &EfiPciIoProtocolGuid, NULL, &PciIo
  );
  if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[MySwitchLabDxe]: Cant find pciioprotocol from this handle\n"));
      return;
  }

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint8, PCI_HDR_TYPE_OFF, 1, &HdrTypeReg);
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MySwitchLabDxe]: Failed to get the headertype pcie config reading\n"));
    return;
  }

  if ((HdrTypeReg & 0x7F) != 1) {
    DEBUG ((DEBUG_INFO, "[MySwitchLabDxe]: This is endpoint, skip finding the ep under switch\n"));
    return;
  }

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint16, PCI_STATUS_OFF, 1, &StatusReg);
  if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "[MySwitchLabDxe]: Cant get the Status register\n"));
      return;
  }

  if ((StatusReg & BIT(4)) == 0) {
    DEBUG ((DEBUG_INFO, "[MySwitchLabDxe]: Capabilities not exist\n"));
    return;
  }

  PcieCapReg = PcieCapWalk(PciIo);
  if (PcieCapReg == 0xFFFF) {
    DEBUG ((DEBUG_WARN, "[MySwitchLabDxe]: Pcie capabilities not eixst\n"));
    return;
  }

  PortType = (UINT8)((PcieCapReg >> 4) & 0xF);

  if (PortType == PCI_ROOTPORT_TYPE) {
    DEBUG ((DEBUG_INFO, "[MySwitchLabDxe]: root port\n"));
  } else if (PortType == PCI_UPSTREAM_TYPE) {
    DEBUG ((DEBUG_INFO, "[MySwitchLabDxe]: upstream\n"));
  } else if (PortType == PCI_DOWNSTREAM_TYPE) {
    DEBUG ((DEBUG_INFO, "[MySwitchLabDxe]: downstream\n"));
  }

  // BridgeCheck = (PcieCapReg & ((BIT(3) - 1) << 4)) >> 4;
  // if (BridgeCheck & BIT(0))
  // if ((PcieCapReg & BIT(4)) == 0) {
  //   DEBUG ((DEBUG_INFO, "[MySwitchLabDxe]: Rootport \n"));
  // }
  // if ((PcieCapReg & BIT(5)) == 0) {
  //   DEBUG ((DEBUG_INFO, "[MySwitchLabDxe]: Upstream \n"));
  // }
  // if ((PcieCapReg & BIT(6)) == 0) {
  //   DEBUG ((DEBUG_INFO, "[MySwitchLabDxe]: Downstream \n"));
  // }
}


VOID
EFIAPI
OnProtocolInstalled(
    EFI_EVENT   Event,
    VOID*       Context
    )
{
  EFI_STATUS  Status;
  EFI_HANDLE  *Handles;
  UINTN       Size;

  UINTN       HandleCount;

  // Status = gBS->LocateHandleBuffer(ByRegistration, mReg, NULL, &Handle);
  Status = gBS->LocateHandleBuffer(
    ByProtocol, &gEfiPciIoProtocolGuid, NULL, &Size, &Handles
    );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MySwitchLabPkg] Failed to locate the handles buffer from pciioprotocolguid\n"));
    return;
  }

  for (HandleCount = 0; HandleCount < Size; HandleCount++) {
    InspectHandle(Handles[HandleCount]);
  }
}

VOID
EFIAPI
OnIPMISend(
    EFI_Event   Event,
    VOID*       Context
    )
{
    // IPMI Send mRecord
}

EFI_STATUS
EFIAPI
MySwitchLabDxeEntryPoint(
    IN EFI_HANDLE       ImageHandle,
    IN EFI_SYSTEM_TABLE *SystemTable
    )
{
    EFI_STATUS  Status;

    DEBUG ((DEBUG_INFO, "[MySwitchLabDxe]: This is MySwitchLabDxe Entry Point\n"));

    Status = gBS->CreateEvent(EVT_SIGNAL_NOTIFY, TPL_CALLBACK, &OnProtocolInstalled, NULL, &mMyProtocolEvent);

    gBS->RegisterProtocolNotify(mMyProtocolEvent, &mEfiPciIoProtocolGuid, &mReg);

    gBS->SignalEvent(mMyProtocolEvent);

    Status = gBS->CreateEventEx(EVT_SIGNAL_NOTIFY, TPL_CALLBACK, &OnIPMISend, NULL, &mMyIPMISendEvent);

    return EFI_SUCCESS;
}
