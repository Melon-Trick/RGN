package fr.vriege.beyondthestar.platform.minecraft.fabric.config;

import java.util.ArrayList;
import java.util.List;
import java.util.Properties;

/** Small typed configuration reader with consistent fallback and diagnostics. */
final class TypedProperties {
    private final Properties properties;
    private final List<String> warnings = new ArrayList<>();

    TypedProperties(Properties properties) {
        this.properties = properties;
    }

    int integer(String key, int fallback, int minimum, int maximum) {
        String raw = raw(key);
        if (raw == null) {
            return fallback;
        }
        try {
            int value = Integer.parseInt(raw);
            if (value < minimum || value > maximum) {
                return invalid(key, raw, fallback, "expected " + minimum + ".." + maximum);
            }
            return value;
        } catch (NumberFormatException ignored) {
            return invalid(key, raw, fallback, "expected an integer");
        }
    }

    long longInteger(String key, long fallback, long minimum, long maximum) {
        String raw = raw(key);
        if (raw == null) {
            return fallback;
        }
        try {
            long value = Long.parseLong(raw);
            if (value < minimum || value > maximum) {
                return invalid(key, raw, fallback, "expected " + minimum + ".." + maximum);
            }
            return value;
        } catch (NumberFormatException ignored) {
            return invalid(key, raw, fallback, "expected an integer");
        }
    }

    float decimal(String key, float fallback, float minimum, float maximum) {
        String raw = raw(key);
        if (raw == null) {
            return fallback;
        }
        try {
            float value = Float.parseFloat(raw);
            if (!Float.isFinite(value) || value < minimum || value > maximum) {
                return invalid(key, raw, fallback, "expected a finite value in " + minimum + ".." + maximum);
            }
            return value;
        } catch (NumberFormatException ignored) {
            return invalid(key, raw, fallback, "expected a decimal number");
        }
    }

    boolean bool(String key, boolean fallback) {
        String raw = raw(key);
        if (raw == null) {
            return fallback;
        }
        if (raw.equalsIgnoreCase("true")) {
            return true;
        }
        if (raw.equalsIgnoreCase("false")) {
            return false;
        }
        return invalid(key, raw, fallback, "expected true or false");
    }

    List<String> warnings() {
        return List.copyOf(warnings);
    }

    private String raw(String key) {
        String value = properties.getProperty(key);
        return value == null || value.isBlank() ? null : value.trim();
    }

    private <T> T invalid(String key, String value, T fallback, String expectation) {
        warnings.add(key + "='" + value + "' is invalid (" + expectation + "); using " + fallback);
        return fallback;
    }
}
