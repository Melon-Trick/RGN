package fr.vriege.rgn;

/** Run in a separate JVM against the retained1.140 library, before any receipt slot is linked. */
final class JavaDrivenReceiptOldAbiTest {
    private JavaDrivenReceiptOldAbiTest() {}

    public static void main(String[] args) {
        try {
            RGN.loadDefault();
        } catch (IllegalStateException expected) {
            if (!expected.getMessage().contains("older than required ABI 1.141")) throw expected;
            System.out.println("Java_receipt_old_abi rejected=1 before_new_slot_binding=1");
            return;
        }
        throw new AssertionError("an older table must be rejected before binding receipt slots");
    }
}
