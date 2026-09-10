package fr.vriege.beyondthestar.platform.minecraft.camera.rotation;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertInstanceOf;
import static org.junit.jupiter.api.Assertions.assertThrows;

import fr.vriege.beyondthestar.platform.minecraft.camera.config.CameraFollowConfig;
import fr.vriege.beyondthestar.platform.minecraft.contract.camera.CameraIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.lang.reflect.Constructor;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.RecordComponent;
import java.util.Arrays;
import org.junit.jupiter.api.Test;

final class CameraParameterContractTest {
    @Test
    void everyPositiveParameterPreservesItsDomainAndErrorMessage() throws ReflectiveOperationException {
        Object[] examples = {
            CameraIntent.idle(),
            CameraFollowConfig.defaults(),
            new RotationConstraints(0.25, 120.0, 240.0, 720.0),
            RotationSmoothingProfile.criticallyDamped()
        };
        int parameters = 0;
        int rejected = 0;
        int accepted = 0;
        for (Object example : examples) {
            RecordComponent[] fields = example.getClass().getRecordComponents();
            Class<?>[] types =
                    Arrays.stream(fields).map(RecordComponent::getType).toArray(Class<?>[]::new);
            Constructor<?> constructor = example.getClass().getConstructor(types);
            Object[] values = new Object[fields.length];
            for (int index = 0; index < fields.length; index++) {
                values[index] = fields[index].getAccessor().invoke(example);
            }
            for (int index = 0; index < fields.length; index++) {
                RecordComponent field = fields[index];
                if ((field.getType() != float.class && field.getType() != double.class)
                        || field.getName().equals("dampingRatio")) {
                    continue;
                }
                parameters++;
                boolean narrow = field.getType() == float.class;
                double minimum = narrow ? Float.MIN_VALUE : Double.MIN_VALUE;
                double maximum = narrow ? Float.MAX_VALUE : Double.MAX_VALUE;
                double normal = narrow ? Float.MIN_NORMAL : Double.MIN_NORMAL;
                Object original = values[index];
                for (double invalid : new double[] {
                    Double.NEGATIVE_INFINITY, -maximum, -minimum, -0.0, 0.0, Double.POSITIVE_INFINITY, Double.NaN
                }) {
                    values[index] = boxed(narrow, invalid);
                    InvocationTargetException failure =
                            assertThrows(InvocationTargetException.class, () -> constructor.newInstance(values));
                    IllegalArgumentException cause =
                            assertInstanceOf(IllegalArgumentException.class, failure.getCause());
                    assertEquals(field.getName() + " must be positive", cause.getMessage());
                    rejected++;
                }
                for (double valid : new double[] {minimum, normal, 0.5, 1.0, maximum}) {
                    values[index] = boxed(narrow, valid);
                    Object result = constructor.newInstance(values);
                    assertEquals(values[index], field.getAccessor().invoke(result));
                    accepted++;
                }
                values[index] = original;
            }
        }
        assertEquals(16, parameters);
        assertEquals(112, rejected);
        assertEquals(80, accepted);
    }

    private static Object boxed(boolean narrow, double value) {
        // Separate returns avoid numeric promotion of a Float/Double conditional expression.
        if (narrow) {
            return Float.valueOf((float) value);
        }
        return Double.valueOf(value);
    }

    @Test
    void dampingKeepsItsSeparateNonNegativeDomain() {
        for (double value : new double[] {-0.0, 0.0, Double.MIN_VALUE, Double.MAX_VALUE}) {
            assertEquals(value, RotationSmoothingProfile.spring(4.0, value).dampingRatio());
        }
        for (double value :
                new double[] {-Double.MIN_VALUE, Double.NEGATIVE_INFINITY, Double.POSITIVE_INFINITY, Double.NaN}) {
            IllegalArgumentException failure =
                    assertThrows(IllegalArgumentException.class, () -> RotationSmoothingProfile.spring(4.0, value));
            assertEquals("dampingRatio must be non-negative", failure.getMessage());
        }
    }

    @Test
    void constructorFailureOrderIsPreserved() {
        assertEquals(
                "lookDirection",
                assertThrows(NullPointerException.class, () -> new CameraIntent(null, 0.0F, 0.0F, 0.0F, false))
                        .getMessage());
        assertEquals(
                "responseTimeSeconds must be positive",
                assertThrows(
                                IllegalArgumentException.class,
                                () -> new CameraIntent(WorldVector.ZERO, 0.0F, 0.0F, 0.0F, false))
                        .getMessage());
        assertEquals(
                "responseTimeSeconds must be positive",
                assertThrows(
                                IllegalArgumentException.class,
                                () -> new CameraFollowConfig(0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, null, null))
                        .getMessage());
        assertEquals(
                "responseTimeSeconds must be positive",
                assertThrows(IllegalArgumentException.class, () -> new RotationConstraints(0.0, 0.0, 0.0, 0.0))
                        .getMessage());
        assertEquals(
                "mode",
                assertThrows(NullPointerException.class, () -> new RotationSmoothingProfile(null, null, 0.0, 0.0, -1.0))
                        .getMessage());
    }
}
