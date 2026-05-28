# JSON5e - Enhanced JSON Format

JSON5e extends JSON with additional features for improved developer experience and configuration management.

---

## Supported Value Types

| Type     | Example                |
| -------- | ---------------------- |
| Object   | `{ key: value }`       |
| Array    | `[1, 2, 3]`            |
| String   | `"text"`, `'text'`     |
| Integer  | `42`, `0xFF`, `0b1010` |
| Floating | `3.14`, `1e-3`         |
| Boolean  | `true`, `false`        |
| Null     | `null`                 |

---

## Features

### 1. Comments

Both single-line and multi-line comments are supported:

```json5
// This is a single-line comment
{
    /* Multi-line
       comments are supported */
    key: "value"
}
```

---

### 2. Multiline Strings

Two ways to write multiline strings:

```json5
{
    // Line continuation (newline is removed)
    str1: "this is a \
multi-line string",

    // Raw multiline (newline is preserved)
    str2: "this is a
multi-line string"
}
```

---

### 3. Trailing Commas

Trailing commas are allowed in both objects and arrays:

```json5
{
    items: [1, 2, 3,],
    object: {
        a: 1,
        b: 2,
    },
}
```

---

### 4. Unquoted Identifiers

Object keys and simple values may be unquoted:

```json5
{
    unquoted: valid,
    multipleWords: simple value,
    spaced: internal  whitespace  preserved,
    'quoted still works': true
}
```

#### Rules

* Leading/trailing whitespace is trimmed
* Internal whitespace is preserved
* Values are interpreted as:

  * **boolean** (`true`, `false`)
  * **null**
  * **number** (if fully parsed)
  * otherwise -> **string**

#### Restrictions

Unquoted values **cannot contain**:

```
[] {} : , " ' \ $ @
```

Example:

```json5
{
    needsQuotes: "value with: colon",
    alsoNeedsQuotes: 'value with [brackets]'
}
```

---

### 5. Flexible Quotes

Both single and double quotes are supported:

```json5
{
    single: 'value',
    double: "value",
    mixed: 'can use "quotes" inside'
}
```

---

### 6. Enhanced Number Formats

```json5
{
    hex: 0xDEAD_beef,
    binary: 0b1010_0101,
    decimal: 1_000_000,
    positive: +42,
    negative: -17
}
```

#### Notes

* Numbers must be **fully valid** to be parsed as numeric
* Otherwise they are treated as strings

---

### 7. Import Directive

Include external JSON5e files using `@import`:

```json5
{
    elements: [
        @import "form.json",
        @import "../shared/common.json"
    ]
}
```

#### Behaviour

* Paths:

  * relative -> resolved against current file
  * absolute -> used as-is
* Parsed recursively
* Circular imports -> **error**

#### Object merging

```json5
{
    @import "base.json",
    override: true
}
```

Imported object is merged into current object.

---

### 8. Environment Variables

```json5
{
    user: ${USER},
    home: $HOME
}
```

#### Rules

* Supported forms:

  * `$VAR`
  * `${VAR}`
* Resolved during parsing
* If variable is missing -> **error**

> ❗ Default values (`${VAR:-default}`) are **not supported**

---

### 9. String Concatenation

Adjacent string fragments are automatically concatenated:

```json5
{
    message: "This string " "is automatically " "concatenated",
    mixed: "Hello " ${USER} "!"
}
```

---

### 10. Implicit Array Elements

Empty elements inside arrays are allowed:

```json5
[1, , 3]
```

Equivalent to:

```json
[1, {}, 3]
```

---

## Complete Example

```json5
// Application configuration
{
    name: 'my-app',
    port: 0x1F90,

    features: [
        'comments',
        'trailing commas',
        unquoted values,
        "mixed quoting",
    ],

    enabled: true,
    delta: +10,

    styling: {
        width: 15% +10px,
        margin: 10px 15px 10px 5px,
        filter: brightness(150%) blur(2px),
        content: "quoted: because it contains {braces}"
    },

    arrays: [
        "we shouldn't forget",
        'arrays can have',
        trailing commas too,
    ],

    strings: {
        continued: "this is a \
multi-line string",
        literal: "this is a
multi-line string"
    },

    elements: [
        @import "form.json",
        @import "dir/form2.json",
    ],

    database: {
        host: ${DB_HOST},
        port: ${DB_PORT}
    },

    message: "Hello " ${USER} "!"
}
```

---

## Objects

```json5
{
    key: value,
    another: 123,
}
```

### Rules

* Keys **must resolve to strings**
* Keys may be:

  * quoted (`"key"`, `'key'`)
  * unquoted (`key`)
* Trailing comma is **allowed**

### Errors

* Missing colon -> error
* Non-string key -> error

---

## Arrays

```json5
[
    1,
    2,
    3,
]
```

### Rules

* Trailing comma is **allowed**
* Elements are parsed sequentially

### Implicit Elements (JSON5e only)

```json5
[1, , 3]
```

Becomes:

```json
[1, {}, 3]
```

---

## Strings

### Quoted Strings

```json5
"double quoted"
'single quoted'
""" "triple quoted text" """
```

### Features

* Standard escape sequences:

  * `\n`, `\t`, `\\`, `\"`, `\'`
* Unicode:

  * `\uXXXX` (BMP only)

### Multiline Strings

#### Line continuation

```json5
"line 1 \
line 2"
```

#### Literal newline

```json5
"line 1
line 2"
```

---

## Unquoted Literals

```json5
status: active
width: 15% +10px
```

### Rules

* Treated as **strings unless parsed as number/keyword**
* Preserve **internal whitespace**
* Trim **trailing whitespace**

### Cannot contain:

* structural characters:

  ```
  [] {} : , " ' \ $ @
  ```

### Special Cases

| Literal | Result  |
| ------- | ------- |
| `true`  | boolean |
| `false` | boolean |
| `null`  | null    |
| other   | string  |

---

## Numbers

### Supported Formats

| Format       | Example     |
| ------------ | ----------- |
| Decimal      | `42`        |
| Floating     | `3.14`      |
| Scientific   | `1e-3`      |
| Hexadecimal  | `0xFF`      |
| Binary       | `0b1010`    |
| Underscores  | `1_000_000` |
| Leading plus | `+10`       |

### Rules

* Must be **fully consumed** to be numeric
* Otherwise treated as string

---

## Comments

```json5
// single line

/* multi
   line */
```

### Rules

* Ignored during parsing
* Not emitted as tokens

---

## Trailing Commas

Allowed in:

* Objects
* Arrays

```json5
{
    a: 1,
}

[
    1,
    2,
]
```

---

## String Concatenation

Adjacent string fragments are automatically joined:

```json5
message: "Hello " "World"
```

Result:

```json
"Hello World"
```

### Works with:

* quoted strings
* unquoted literals
* environment variables

---

## Environment Variables

### Syntax

```json5
$VAR
${VAR}
```

### Example

```json5
user: ${USER}
```

### Rules

* Expanded **during semantic phase**
* Must exist in environment
* Otherwise -> **parse error**

### Not yet supported

```json5
${VAR:-default}
```

(default values not implemented)

---

## Import Directive

### Syntax

```json5
@import "file.json"
```

### Behaviour

* Loads and parses target file
* Returns parsed JSON value

### Path Resolution

| Path type | Behaviour                 |
| --------- | ------------------------ |
| Relative  | relative to current file |
| Absolute  | used directly            |

### Example

```json5
{
    config: @import "config.json"
}
```

---

## Import in Objects

```json5
{
    @import "base.json",
    override: true
}
```

### Behaviour

* Imported object is **merged**
* Uses `operator+=` semantics of JSON type

---

## Import in Arrays

```json5
[
    @import "list.json"
]
```

### Behaviour

* Imported value is inserted as element

---

## Circular Import Detection

* Canonical paths tracked
* Re-import -> **parse error**

---

## Error Handling

Errors include:

* invalid syntax
* unexpected tokens
* unterminated strings/comments
* invalid escapes
* missing environment variables
* failed imports
* circular imports

Each error includes:

* message
* source position (offset, line, column)

---

## Examples

### Basic

```json5
{
    name: 'app',
    version: 1,
    debug: true,
}
```

---

### Advanced

```json5
{
    port: 0x1F90,
    path: "/usr/" ${USER} "/app",
    config: @import "config.json",
    flags: [1, , 3],
}
```

---

## Use Cases

* Configuration files
* Build systems
* CLI tools
* Embedded configuration
* Modular config systems

---

## Benefits over JSON5

* Import system
* Environment variable support
* Unquoted value expressions with preserved whitespace
* More flexible numeric formats
* String concatenation
* Implicit array elements

---

## Limitations

* No streaming parsing (requires full buffer)
* Environment variables must exist
* Unicode escape supports BMP only
* Default values in `${VAR:-default}` not implemented

---

## Summary

JSON5e extends JSON with:

* relaxed syntax (comments, trailing commas)
* expressive literals
* dynamic configuration (imports, env)
* string composition

while keeping:

* deterministic parsing
* strong error reporting
* JSON compatibility
