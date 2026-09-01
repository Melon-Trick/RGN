package fr.vriege.beyondthestar.platform.minecraft.camera.rotation;

/** Common normalized easing curves available to fixed-duration rotations. */
public enum EasingCurve {
    LINEAR,
    SMOOTHSTEP,
    SMOOTHERSTEP,
    SINE_IN,
    SINE_OUT,
    SINE_IN_OUT,
    QUADRATIC_IN,
    QUADRATIC_OUT,
    QUADRATIC_IN_OUT,
    CUBIC_IN,
    CUBIC_OUT,
    CUBIC_IN_OUT,
    QUARTIC_IN,
    QUARTIC_OUT,
    QUARTIC_IN_OUT,
    QUINTIC_IN,
    QUINTIC_OUT,
    QUINTIC_IN_OUT,
    EXPONENTIAL_IN,
    EXPONENTIAL_OUT,
    EXPONENTIAL_IN_OUT,
    CIRCULAR_IN,
    CIRCULAR_OUT,
    CIRCULAR_IN_OUT,
    BACK_IN,
    BACK_OUT,
    BACK_IN_OUT,
    ELASTIC_IN,
    ELASTIC_OUT,
    ELASTIC_IN_OUT,
    BOUNCE_IN,
    BOUNCE_OUT,
    BOUNCE_IN_OUT;

    /** Evaluates the curve for a normalized time, clamping time but preserving intentional overshoot. */
    public double apply(double progress) {
        double value = Math.clamp(progress, 0.0, 1.0);
        return switch (this) {
            case LINEAR -> value;
            case SMOOTHSTEP -> value * value * (3.0 - 2.0 * value);
            case SMOOTHERSTEP -> value * value * value * (value * (value * 6.0 - 15.0) + 10.0);
            case SINE_IN -> 1.0 - Math.cos(value * Math.PI / 2.0);
            case SINE_OUT -> Math.sin(value * Math.PI / 2.0);
            case SINE_IN_OUT -> -(Math.cos(Math.PI * value) - 1.0) / 2.0;
            case QUADRATIC_IN -> value * value;
            case QUADRATIC_OUT -> 1.0 - square(1.0 - value);
            case QUADRATIC_IN_OUT -> value < 0.5 ? 2.0 * value * value : 1.0 - square(-2.0 * value + 2.0) / 2.0;
            case CUBIC_IN -> cube(value);
            case CUBIC_OUT -> 1.0 - cube(1.0 - value);
            case CUBIC_IN_OUT -> value < 0.5 ? 4.0 * cube(value) : 1.0 - cube(-2.0 * value + 2.0) / 2.0;
            case QUARTIC_IN -> power(value, 4);
            case QUARTIC_OUT -> 1.0 - power(1.0 - value, 4);
            case QUARTIC_IN_OUT -> value < 0.5 ? 8.0 * power(value, 4) : 1.0 - power(-2.0 * value + 2.0, 4) / 2.0;
            case QUINTIC_IN -> power(value, 5);
            case QUINTIC_OUT -> 1.0 - power(1.0 - value, 5);
            case QUINTIC_IN_OUT -> value < 0.5 ? 16.0 * power(value, 5) : 1.0 - power(-2.0 * value + 2.0, 5) / 2.0;
            case EXPONENTIAL_IN -> value == 0.0 ? 0.0 : Math.pow(2.0, 10.0 * value - 10.0);
            case EXPONENTIAL_OUT -> value == 1.0 ? 1.0 : 1.0 - Math.pow(2.0, -10.0 * value);
            case EXPONENTIAL_IN_OUT -> exponentialInOut(value);
            case CIRCULAR_IN -> 1.0 - Math.sqrt(1.0 - value * value);
            case CIRCULAR_OUT -> Math.sqrt(1.0 - square(value - 1.0));
            case CIRCULAR_IN_OUT ->
                value < 0.5
                        ? (1.0 - Math.sqrt(1.0 - square(2.0 * value))) / 2.0
                        : (Math.sqrt(1.0 - square(-2.0 * value + 2.0)) + 1.0) / 2.0;
            case BACK_IN -> backIn(value);
            case BACK_OUT -> backOut(value);
            case BACK_IN_OUT -> backInOut(value);
            case ELASTIC_IN -> elasticIn(value);
            case ELASTIC_OUT -> elasticOut(value);
            case ELASTIC_IN_OUT -> elasticInOut(value);
            case BOUNCE_IN -> 1.0 - bounceOut(1.0 - value);
            case BOUNCE_OUT -> bounceOut(value);
            case BOUNCE_IN_OUT ->
                value < 0.5 ? (1.0 - bounceOut(1.0 - 2.0 * value)) / 2.0 : (1.0 + bounceOut(2.0 * value - 1.0)) / 2.0;
        };
    }

    private static double exponentialInOut(double value) {
        if (value == 0.0 || value == 1.0) {
            return value;
        }
        return value < 0.5
                ? Math.pow(2.0, 20.0 * value - 10.0) / 2.0
                : (2.0 - Math.pow(2.0, -20.0 * value + 10.0)) / 2.0;
    }

    private static double backIn(double value) {
        double overshoot = 1.70158;
        return (overshoot + 1.0) * cube(value) - overshoot * square(value);
    }

    private static double backOut(double value) {
        double overshoot = 1.70158;
        double shifted = value - 1.0;
        return 1.0 + (overshoot + 1.0) * cube(shifted) + overshoot * square(shifted);
    }

    private static double backInOut(double value) {
        double overshoot = 1.70158 * 1.525;
        if (value < 0.5) {
            double scaled = 2.0 * value;
            return square(scaled) * ((overshoot + 1.0) * scaled - overshoot) / 2.0;
        }
        double shifted = 2.0 * value - 2.0;
        return (square(shifted) * ((overshoot + 1.0) * shifted + overshoot) + 2.0) / 2.0;
    }

    private static double elasticIn(double value) {
        if (value == 0.0 || value == 1.0) {
            return value;
        }
        double constant = 2.0 * Math.PI / 3.0;
        return -Math.pow(2.0, 10.0 * value - 10.0) * Math.sin((value * 10.0 - 10.75) * constant);
    }

    private static double elasticOut(double value) {
        if (value == 0.0 || value == 1.0) {
            return value;
        }
        double constant = 2.0 * Math.PI / 3.0;
        return Math.pow(2.0, -10.0 * value) * Math.sin((value * 10.0 - 0.75) * constant) + 1.0;
    }

    private static double elasticInOut(double value) {
        if (value == 0.0 || value == 1.0) {
            return value;
        }
        double constant = 2.0 * Math.PI / 4.5;
        return value < 0.5
                ? -(Math.pow(2.0, 20.0 * value - 10.0) * Math.sin((20.0 * value - 11.125) * constant)) / 2.0
                : Math.pow(2.0, -20.0 * value + 10.0) * Math.sin((20.0 * value - 11.125) * constant) / 2.0 + 1.0;
    }

    private static double bounceOut(double value) {
        double divisor = 2.75;
        double coefficient = 7.5625;
        if (value < 1.0 / divisor) {
            return coefficient * value * value;
        }
        if (value < 2.0 / divisor) {
            double shifted = value - 1.5 / divisor;
            return coefficient * shifted * shifted + 0.75;
        }
        if (value < 2.5 / divisor) {
            double shifted = value - 2.25 / divisor;
            return coefficient * shifted * shifted + 0.9375;
        }
        double shifted = value - 2.625 / divisor;
        return coefficient * shifted * shifted + 0.984375;
    }

    private static double square(double value) {
        return value * value;
    }

    private static double cube(double value) {
        return value * value * value;
    }

    private static double power(double value, int exponent) {
        return Math.pow(value, exponent);
    }
}
