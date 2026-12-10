/* irq98.cpp - the Solo-1's interrupt for ES1969.sys on Windows 98 SE.
 *
 * Windows 98 SE's PortCls connects the IInterruptSync object (Connect() returns success) but
 * never runs the service routines registered with it: the adapter's ISR was never entered
 * while IRQ 5 kept firing, and VPICD masked the unclaimed line. An ISR connected directly with
 * IoConnectInterrupt on the same translated vector is called. So the adapter's ISR is connected
 * here as well, and runs from NTKERN's interrupt object.
 */
#include <portcls.h>

NTSTATUS InterruptServiceRoutine(PINTERRUPTSYNC InterruptSync, PVOID DynamicContext);

static PKINTERRUPT irq98;

static BOOLEAN __stdcall isr98(PKINTERRUPT, PVOID ctx)
{
    return NT_SUCCESS(InterruptServiceRoutine(NULL, ctx));
}

NTSTATUS Irq98Connect(PRESOURCELIST ResourceList, PVOID Context)
{
    PCM_PARTIAL_RESOURCE_DESCRIPTOR d = ResourceList->FindTranslatedInterrupt(0);
    if (irq98)
        return STATUS_SUCCESS;
    if (!d)
        return STATUS_INSUFFICIENT_RESOURCES;
    return IoConnectInterrupt(&irq98, isr98, Context, NULL, d->u.Interrupt.Vector,
                              (KIRQL)d->u.Interrupt.Level, (KIRQL)d->u.Interrupt.Level,
                              (d->Flags & CM_RESOURCE_INTERRUPT_LATCHED) ? Latched : LevelSensitive,
                              d->ShareDisposition == CmResourceShareShared, d->u.Interrupt.Affinity, FALSE);
}
