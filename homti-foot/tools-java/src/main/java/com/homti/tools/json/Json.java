package com.homti.tools.json;

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/**
 * Minimal, dependency-free JSON reader/writer for the HOMTI FOOT tools.
 *
 * <p>The tools must run on a bare JDK (brief: Java 17+ utilities with no
 * heavy dependencies), so this is a small recursive-descent parser covering
 * the full JSON grammar: objects, arrays, strings with escapes, numbers,
 * booleans and null. It is strict — trailing commas and single quotes are
 * rejected — because tool inputs should fail loudly, not guess.
 */
public final class Json {

    /** A parsed JSON value: Map, List, String, Double, Boolean or null. */
    // Not `sealed`: the permits clause sits outside the interface body, so it
    // cannot see the nested records declared inside it. The six records below
    // are the only implementations, which is what mattered.
    public interface Value {

        record ObjectValue(Map<String, Value> fields) implements Value {}

        record ArrayValue(List<Value> items) implements Value {}

        record StringValue(String value) implements Value {}

        record NumberValue(double value) implements Value {}

        record BoolValue(boolean value) implements Value {}

        record NullValue() implements Value {}
    }

    private Json() {}

    // ------------------------------------------------------------------
    // reading
    // ------------------------------------------------------------------

    public static Value parse(String text) {
        final Parser p = new Parser(text);
        final Value v = p.parseValue();
        p.skipWhitespace();
        if (!p.atEnd()) {
            throw p.error("trailing content after JSON value");
        }
        return v;
    }

    // ------------------------------------------------------------------
    // writing
    // ------------------------------------------------------------------

    public static String write(Value value) {
        final StringBuilder sb = new StringBuilder(128);
        writeValue(value, sb, -1, 0);
        return sb.toString();
    }

    public static String writePretty(Value value) {
        final StringBuilder sb = new StringBuilder(256);
        writeValue(value, sb, 2, 0);
        sb.append('\n');
        return sb.toString();
    }

    private static void writeValue(Value v, StringBuilder sb, int indent, int depth) {
        if (v == null || v instanceof Value.NullValue) {
            sb.append("null");
            return;
        }
        if (v instanceof Value.StringValue s) {
            writeString(s.value(), sb);
            return;
        }
        if (v instanceof Value.NumberValue n) {
            final double d = n.value();
            if (d == Math.rint(d) && !Double.isInfinite(d) && Math.abs(d) < 1e15) {
                sb.append((long) d);
            } else {
                sb.append(d);
            }
            return;
        }
        if (v instanceof Value.BoolValue b) {
            sb.append(b.value() ? "true" : "false");
            return;
        }
        if (v instanceof Value.ArrayValue a) {
            if (a.items().isEmpty()) {
                sb.append("[]");
                return;
            }
            sb.append('[');
            for (int i = 0; i < a.items().size(); i++) {
                if (i > 0) {
                    sb.append(',');
                }
                newline(sb, indent, depth + 1);
                writeValue(a.items().get(i), sb, indent, depth + 1);
            }
            newline(sb, indent, depth);
            sb.append(']');
            return;
        }
        final Value.ObjectValue o = (Value.ObjectValue) v;
        if (o.fields().isEmpty()) {
            sb.append("{}");
            return;
        }
        sb.append('{');
        int i = 0;
        for (Map.Entry<String, Value> e : o.fields().entrySet()) {
            if (i++ > 0) {
                sb.append(',');
            }
            newline(sb, indent, depth + 1);
            writeString(e.getKey(), sb);
            sb.append(indent >= 0 ? ": " : ":");
            writeValue(e.getValue(), sb, indent, depth + 1);
        }
        newline(sb, indent, depth);
        sb.append('}');
    }

    private static void newline(StringBuilder sb, int indent, int depth) {
        if (indent < 0) {
            return;
        }
        sb.append('\n');
        sb.append(" ".repeat(indent * depth));
    }

    public static void writeString(String s, StringBuilder sb) {
        sb.append('"');
        for (int i = 0; i < s.length(); i++) {
            final char c = s.charAt(i);
            switch (c) {
                case '"' -> sb.append("\\\"");
                case '\\' -> sb.append("\\\\");
                case '\n' -> sb.append("\\n");
                case '\r' -> sb.append("\\r");
                case '\t' -> sb.append("\\t");
                case '\b' -> sb.append("\\b");
                case '\f' -> sb.append("\\f");
                default -> {
                    if (c < 0x20) {
                        sb.append(String.format("\\u%04x", (int) c));
                    } else {
                        sb.append(c);
                    }
                }
            }
        }
        sb.append('"');
    }

    // ------------------------------------------------------------------
    // helpers (null-safe accessors used by the tools)
    // ------------------------------------------------------------------

    public static Value.ObjectValue asObject(Value v, String where) {
        if (!(v instanceof Value.ObjectValue o)) {
            throw new IllegalArgumentException(where + ": expected an object, got " + typeName(v));
        }
        return o;
    }

    public static Value.ArrayValue asArray(Value v, String where) {
        if (!(v instanceof Value.ArrayValue a)) {
            throw new IllegalArgumentException(where + ": expected an array, got " + typeName(v));
        }
        return a;
    }

    public static String asString(Value v, String where) {
        if (!(v instanceof Value.StringValue s)) {
            throw new IllegalArgumentException(where + ": expected a string, got " + typeName(v));
        }
        return s.value();
    }

    public static double asNumber(Value v, String where) {
        if (!(v instanceof Value.NumberValue n)) {
            throw new IllegalArgumentException(where + ": expected a number, got " + typeName(v));
        }
        return n.value();
    }

    public static String typeName(Value v) {
        if (v == null || v instanceof Value.NullValue) {
            return "null";
        }
        if (v instanceof Value.ObjectValue) {
            return "object";
        }
        if (v instanceof Value.ArrayValue) {
            return "array";
        }
        if (v instanceof Value.StringValue) {
            return "string";
        }
        if (v instanceof Value.NumberValue) {
            return "number";
        }
        return "boolean";
    }

    /** Convenience builders used when constructing output documents. */
    public static Value.ObjectValue obj() {
        return new Value.ObjectValue(new LinkedHashMap<>());
    }

    public static Value.ArrayValue arr(List<Value> items) {
        return new Value.ArrayValue(items);
    }

    public static Value str(String s) {
        return new Value.StringValue(s);
    }

    public static Value num(double d) {
        return new Value.NumberValue(d);
    }

    public static Value bool(boolean b) {
        return new Value.BoolValue(b);
    }

    // ------------------------------------------------------------------
    // parser
    // ------------------------------------------------------------------

    private static final class Parser {
        private final String text;
        private int pos;

        Parser(String text) {
            this.text = text;
        }

        boolean atEnd() {
            return pos >= text.length();
        }

        IllegalArgumentException error(String msg) {
            int line = 1;
            int col = 1;
            for (int i = 0; i < pos && i < text.length(); i++) {
                if (text.charAt(i) == '\n') {
                    line++;
                    col = 1;
                } else {
                    col++;
                }
            }
            return new IllegalArgumentException("JSON error at line " + line + ", col " + col
                + ": " + msg);
        }

        void skipWhitespace() {
            while (pos < text.length()) {
                final char c = text.charAt(pos);
                if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                    pos++;
                } else {
                    break;
                }
            }
        }

        char peek() {
            if (atEnd()) {
                throw error("unexpected end of input");
            }
            return text.charAt(pos);
        }

        void expect(char c) {
            if (atEnd() || text.charAt(pos) != c) {
                throw error("expected '" + c + "'");
            }
            pos++;
        }

        Value parseValue() {
            skipWhitespace();
            final char c = peek();
            return switch (c) {
                case '{' -> parseObject();
                case '[' -> parseArray();
                case '"' -> str(parseString());
                case 't' -> parseKeyword("true", bool(true));
                case 'f' -> parseKeyword("false", bool(false));
                case 'n' -> parseKeyword("null", new Value.NullValue());
                default -> {
                    if (c == '-' || (c >= '0' && c <= '9')) {
                        yield parseNumber();
                    }
                    throw error("unexpected character '" + c + "'");
                }
            };
        }

        Value parseKeyword(String word, Value value) {
            if (!text.startsWith(word, pos)) {
                throw error("expected '" + word + "'");
            }
            pos += word.length();
            return value;
        }

        Value parseObject() {
            expect('{');
            final Map<String, Value> fields = new LinkedHashMap<>();
            skipWhitespace();
            if (!atEnd() && peek() == '}') {
                pos++;
                return new Value.ObjectValue(fields);
            }
            while (true) {
                skipWhitespace();
                if (peek() != '"') {
                    throw error("expected a string key");
                }
                final String key = parseString();
                skipWhitespace();
                expect(':');
                final Value v = parseValue();
                if (fields.put(key, v) != null) {
                    throw error("duplicate key '" + key + "'");
                }
                skipWhitespace();
                final char c = peek();
                if (c == ',') {
                    pos++;
                    continue;
                }
                if (c == '}') {
                    pos++;
                    return new Value.ObjectValue(fields);
                }
                throw error("expected ',' or '}'");
            }
        }

        Value parseArray() {
            expect('[');
            final List<Value> items = new ArrayList<>();
            skipWhitespace();
            if (!atEnd() && peek() == ']') {
                pos++;
                return new Value.ArrayValue(items);
            }
            while (true) {
                items.add(parseValue());
                skipWhitespace();
                final char c = peek();
                if (c == ',') {
                    pos++;
                    continue;
                }
                if (c == ']') {
                    pos++;
                    return new Value.ArrayValue(items);
                }
                throw error("expected ',' or ']'");
            }
        }

        String parseString() {
            expect('"');
            final StringBuilder sb = new StringBuilder();
            while (true) {
                if (atEnd()) {
                    throw error("unterminated string");
                }
                final char c = text.charAt(pos++);
                if (c == '"') {
                    return sb.toString();
                }
                if (c == '\\') {
                    if (atEnd()) {
                        throw error("unterminated escape");
                    }
                    final char e = text.charAt(pos++);
                    switch (e) {
                        case '"' -> sb.append('"');
                        case '\\' -> sb.append('\\');
                        case '/' -> sb.append('/');
                        case 'b' -> sb.append('\b');
                        case 'f' -> sb.append('\f');
                        case 'n' -> sb.append('\n');
                        case 'r' -> sb.append('\r');
                        case 't' -> sb.append('\t');
                        case 'u' -> {
                            if (pos + 4 > text.length()) {
                                throw error("bad \\u escape");
                            }
                            final String hex = text.substring(pos, pos + 4);
                            pos += 4;
                            try {
                                sb.append((char) Integer.parseInt(hex, 16));
                            } catch (NumberFormatException ex) {
                                throw error("bad \\u escape '" + hex + "'");
                            }
                        }
                        default -> throw error("bad escape '\\" + e + "'");
                    }
                } else if (c < 0x20) {
                    throw error("unescaped control character in string");
                } else {
                    sb.append(c);
                }
            }
        }

        Value parseNumber() {
            final int start = pos;
            if (!atEnd() && peek() == '-') {
                pos++;
            }
            while (!atEnd() && Character.isDigit(text.charAt(pos))) {
                pos++;
            }
            if (!atEnd() && text.charAt(pos) == '.') {
                pos++;
                while (!atEnd() && Character.isDigit(text.charAt(pos))) {
                    pos++;
                }
            }
            if (!atEnd() && (text.charAt(pos) == 'e' || text.charAt(pos) == 'E')) {
                pos++;
                if (!atEnd() && (text.charAt(pos) == '+' || text.charAt(pos) == '-')) {
                    pos++;
                }
                while (!atEnd() && Character.isDigit(text.charAt(pos))) {
                    pos++;
                }
            }
            final String raw = text.substring(start, pos);
            try {
                return num(Double.parseDouble(raw));
            } catch (NumberFormatException ex) {
                throw error("bad number '" + raw + "'");
            }
        }
    }
}
