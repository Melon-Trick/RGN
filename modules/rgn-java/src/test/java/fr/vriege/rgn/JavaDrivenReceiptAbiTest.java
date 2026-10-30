package fr.vriege.rgn;

import fr.vriege.rgn.internal.NativeAbiLayoutTest;

/** ABI catalog and legacy driven consumer on the additive native receipt transport. */
final class JavaDrivenReceiptAbiTest {
    private JavaDrivenReceiptAbiTest() {}

    public static void main(String[] args) {
        NativeAbiLayoutTest.run();
        JavaDrivenMotionTest.run();
        System.out.println("java_driven_receipt_abi=1 legacy_driven=1");
    }
}
