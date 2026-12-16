# Syntax Analyzer

This section specifies the syntax analyzer of **HELIX (Health Event Logic Interchange eXpression)**. The specification uses the ISO C11 implementation in `include/token.h`, `src/token.c`, `src/keywords.c`, `src/lexer.c`, `src/parser.c`, and `include/ast.h` as the primary reference. Every terminal table, grammar rule, derivation, and parse tree matches the actual C compiler front-end.

---

## 1. Terminal Symbols

The HELIX lexical analyzer (`src/lexer.c`) reads UTF-8 source bytes and emits a sequence of `Token` values. Each token has one of 47 `TokenType` values defined in `include/token.h`. The parser (`src/parser.c`) reads this token stream as the terminal alphabet of the HELIX grammar.

### 1.1 Reserved Keywords (`TOKEN_KW_*`)

HELIX defines 21 lowercase reserved words in `src/keywords.c`. The lexer checks each scanned word against a sorted keyword table with binary search. A match emits a keyword token instead of `TOKEN_IDENTIFIER`.

| # | `TokenType` Enum | Lexeme | Diagnostic Description (`src/token.c`) | Grammatical Role |
| :- | :--- | :--- | :--- | :--- |
| 1 | `TOKEN_KW_RULE` | `rule` | `'rule'` | Starts a rule declaration and closes `end rule`. |
| 2 | `TOKEN_KW_INTENT` | `intent` | `'intent'` | Starts a clinical intent declaration. |
| 3 | `TOKEN_KW_BIND` | `bind` | `'bind'` | Starts a data or site bind block and closes `end bind`. |
| 4 | `TOKEN_KW_SITE` | `site` | `'site'` | Starts a site declaration or a `bind site` block. |
| 5 | `TOKEN_KW_SOURCE` | `source` | `'source'` | Starts a data source declaration; valid member name after `.` or `->`. |
| 6 | `TOKEN_KW_TERMINOLOGY` | `terminology` | `'terminology'` | Starts a terminology declaration or mapping; valid member name after `.` or `->`. |
| 7 | `TOKEN_KW_SCHEDULE` | `schedule` | `'schedule'` | Starts a schedule declaration; valid member name after `.` or `->`. |
| 8 | `TOKEN_KW_WHEN` | `when` | `'when'` | Starts a conditional block, an event trigger, or closes `end when`. |
| 9 | `TOKEN_KW_FOR` | `for` | `'for'` | Starts a `for` declaration or an optional subject clause in `when`. |
| 10 | `TOKEN_KW_LET` | `let` | `'let'` | Starts a local variable assignment. |
| 11 | `TOKEN_KW_LATEST` | `latest` | `'latest'` | Starts a `latest` observation query; valid member name after `.` or `->`. |
| 12 | `TOKEN_KW_WHERE` | `where` | `'where'` | Starts a filter clause in `bind`, `latest`, or comparisons. |
| 13 | `TOKEN_KW_AND` | `and` | `'and'` | Logical conjunction operator. |
| 14 | `TOKEN_KW_OR` | `or` | `'or'` | Logical disjunction operator. |
| 15 | `TOKEN_KW_NOT` | `not` | `'not'` | Unary logical negation operator. |
| 16 | `TOKEN_KW_WITHIN` | `within` | `'within'` | Starts a temporal window clause. |
| 17 | `TOKEN_KW_THEN` | `then` | `'then'` | Starts the true branch of a `when` statement. |
| 18 | `TOKEN_KW_ALERT` | `alert` | `'alert'` | Starts an alert action or an `alert level` statement. |
| 19 | `TOKEN_KW_SUPPRESS` | `suppress` | `'suppress'` | Starts a suppression action statement. |
| 20 | `TOKEN_KW_OTHERWISE` | `otherwise` | `'otherwise'` | Starts the optional fallback branch of a `when` statement. |
| 21 | `TOKEN_KW_END` | `end` | `'end'` | Starts a block terminator (`end rule`, `end bind`, `end when`). |

### 1.2 Identifiers and Literals

| # | `TokenType` Enum | Lexeme Pattern | Diagnostic Description (`src/token.c`) | Examples |
| :- | :--- | :--- | :--- | :--- |
| 22 | `TOKEN_IDENTIFIER` | `[a-zA-Z_][a-zA-Z0-9_]*` (not a keyword) | `identifier` | `Hyperkalemia_Alert`, `patient`, `_tmp` |
| 23 | `TOKEN_INT_LIT` | `[0-9]+` | `integer literal` | `0`, `5`, `180` |
| 24 | `TOKEN_FLOAT_LIT` | `[0-9]+\.[0-9]+` | `floating-point literal` | `5.5`, `37.5`, `0.9` |
| 25 | `TOKEN_STRING_LIT` | `"([^"\\\r\n\0]|\\([ntr\\"]))*"` | `string literal` | `"Normal"`, `"A\nB\tC\rD\\E\"F"` |

The function `is_valid_escape()` in `src/lexer.c` accepts only five escape sequences inside `TOKEN_STRING_LIT`:

- `\n`: newline
- `\t`: horizontal tab
- `\r`: carriage return
- `\\`: backslash
- `\"`: double quotation mark

### 1.3 Operators

The lexer uses maximal munch to scan two-character operators before single-character operators.

| # | `TokenType` Enum | Lexeme | Diagnostic Description (`src/token.c`) | Role and Precedence |
| :- | :--- | :--- | :--- | :--- |
| 26 | `TOKEN_ASSIGN` | `:=` | `':='` | Assignment in `let` and delimiter in `bind`. |
| 27 | `TOKEN_EQUAL` | `=` | `'='` | Assignment in `let`, delimiter in `bind`, and equality alias in comparisons. |
| 28 | `TOKEN_EQ` | `==` | `'=='` | Equality comparison (comparison level, non-associative). |
| 29 | `TOKEN_NEQ` | `!=` | `'!='` | Inequality comparison (comparison level, non-associative). |
| 30 | `TOKEN_GT` | `>` | `'>'` | Greater-than comparison (comparison level, non-associative). |
| 31 | `TOKEN_GTE` | `>=` | `'>='` | Greater-or-equal comparison (comparison level, non-associative). |
| 32 | `TOKEN_LT` | `<` | `'<'` | Less-than comparison (comparison level, non-associative). |
| 33 | `TOKEN_LTE` | `<=` | `'<='` | Less-or-equal comparison (comparison level, non-associative). |
| 34 | `TOKEN_ARROW` | `->` | `'->'` | Source mapping, terminology mapping, `bind` delimiter, and postfix arrow navigation. |
| 35 | `TOKEN_PLUS` | `+` | `'+'` | Binary addition (additive level, left-associative). |
| 36 | `TOKEN_MINUS` | `-` | `'-'` | Binary subtraction (additive level, left-associative) and unary negation (negation level, right-associative). |
| 37 | `TOKEN_STAR` | `*` | `'*'` | Binary multiplication (multiplicative level, left-associative). |
| 38 | `TOKEN_SLASH` | `/` | `'/'` | Binary division (multiplicative level, left-associative). |

### 1.4 Delimiters and Punctuation

| # | `TokenType` Enum | Lexeme | Diagnostic Description (`src/token.c`) | Grammatical Role |
| :- | :--- | :--- | :--- | :--- |
| 39 | `TOKEN_COLON` | `:` | `':'` | Optional header delimiter; required after `alert level` and `suppress repeat_of`; `bind` delimiter. |
| 40 | `TOKEN_DOT` | `.` | `'.'` | Postfix member access and event trigger separator. |
| 41 | `TOKEN_COMMA` | `,` | `','` | Argument separator in call lists and `alert` statements. |
| 42 | `TOKEN_LPAREN` | `(` | `'('` | Opens grouped expressions, call argument lists, and source or terminology arguments. |
| 43 | `TOKEN_RPAREN` | `)` | `')'` | Closes grouped expressions, call argument lists, and source or terminology arguments. |
| 44 | `TOKEN_LBRACKET` | `[` | `'['` | Opens postfix index expressions and terminology bracket selectors. |
| 45 | `TOKEN_RBRACKET` | `]` | `']'` | Closes postfix index expressions and terminology bracket selectors. |

### 1.5 Special Sentinel Tokens

| # | `TokenType` Enum | Lexeme | Diagnostic Description (`src/token.c`) | Role |
| :- | :--- | :--- | :--- | :--- |
| 46 | `TOKEN_EOF` | `""` (empty) | `end of file` | Marks the end of the token stream. |
| 47 | `TOKEN_ERROR` | Error lexeme | `lexical error` | Marks a lexical error found during scanning. |

### 1.6 Contextual Keywords and Time Units

HELIX keeps the reserved word table fixed at 21 words. The parser gives extra meaning to specific tokens only in fixed grammatical positions.

1. **Contextual Member Names (after `.` or `->` in postfix expressions, and after `.` in event triggers):**
   The function `is_member_name_token()` in `src/parser.c` accepts `TOKEN_IDENTIFIER` and five reserved keyword tokens:
   `latest` (`TOKEN_KW_LATEST`), `source` (`TOKEN_KW_SOURCE`), `site` (`TOKEN_KW_SITE`), `schedule` (`TOKEN_KW_SCHEDULE`), and `terminology` (`TOKEN_KW_TERMINOLOGY`).
2. **Contextual Words (lexed as `TOKEN_IDENTIFIER`):**
   - `repeat_of`: recognized in `suppress_stmt` only when followed immediately by `:`.
   - `level`: recognized in `alert_stmt` only when followed immediately by `:`.
   - `before` and `now`: recognized in `within_clause` as the optional suffix `before now`. If `before` appears, `now` must follow it.
3. **Time Units (lexed as `TOKEN_IDENTIFIER`):**
   The function `is_valid_time_unit()` in `src/parser.c` checks the identifier after an integer or float literal in `duration_expr`.
   - **12 core time units** (accepted by both the parser in `src/parser.c` and the evaluator in `src/evaluator.c`):
     `s`, `second`, `seconds`, `m`, `minute`, `minutes`, `h`, `hour`, `hours`, `d`, `day`, `days`.
   - **15 extended parser-only time units** (accepted by `src/parser.c`, rejected as unsupported duration units by `src/evaluator.c`):
     `sec`, `secs`, `min`, `mins`, `hr`, `hrs`, `w`, `wk`, `wks`, `week`, `weeks`, `month`, `months`, `year`, `years`.

### 1.7 Whitespace, Comments, and Lexical Error Rules

The function `skip_whitespace_and_comments()` in `src/lexer.c` skips whitespace and comments before each token:

- **Whitespace:** Space (`0x20`), horizontal tab (`\t`), carriage return (`\r`), and newline (`\n`) separate tokens outside string literals. Indentation does not define block structure.
- **Comments:** A `#` character outside a string starts a single-line comment. The lexer skips all characters until `\n`, an embedded NUL byte (`\0`), or end of file.

The lexer emits `TOKEN_ERROR` and records a `DIAG_LEXICAL_ERROR` diagnostic for each invalid input class below:

| Error Category | Example Input | Emitted `TOKEN_ERROR` Lexeme | Diagnostic Message (`src/lexer.c`) |
| :--- | :--- | :--- | :--- |
| Lone exclamation mark | `!ready` | `!` | `Unsupported operator '!'. Use 'not' for logical negation or '!=' for inequality` |
| Bad number with suffix | `123abc` | `123abc` | `Malformed numeric literal '123abc' contains invalid suffix` |
| Bad number with extra dot | `12.34.56` | `12.34.56` | `Malformed numeric literal '12.34.56' has multiple decimal points` |
| Unclosed string literal | `"unclosed` | `Unterminated string` | `Unterminated string literal` (triggers on `\n`, `\r`, or EOF; a trailing `\` does not continue the line) |
| Bad escape sequence | `"bad\q"` | `"bad\q"` | `Invalid escape sequence '\q'` (scanner continues to closing `"` and emits `TOKEN_ERROR`) |
| Invalid character | `@`, `$` | `@`, `$` | `Unrecognized character '@' (0x40)`, `Unrecognized character '$' (0x24)` |
| Embedded NUL byte | `\x00` | `\x00` | `Unrecognized character '\x00' (0x00)` (also flagged inside strings) |

### 1.8 Differences Between C Source Code and Existing Markdown Docs

This appendix follows the C source code where `docs/grammar.md` or `docs/token_reference.md` differs:

1. **String escapes:** `src/lexer.c` (`is_valid_escape`) allows only `\n`, `\t`, `\r`, `\\`, and `\"`. `docs/grammar.md` lists only `\"` and `\\`, and `docs/token_reference.md` shows `\\.` (any character).
2. **Duration identifiers:** `src/parser.c` (`impl_parse_duration_expr`) accepts a bare `TOKEN_IDENTIFIER` as a `duration_expr` (for example, `within window_len`). `docs/grammar.md` omits `| IDENTIFIER`.
3. **Time unit table:** `src/parser.c` (`is_valid_time_unit`) accepts 27 time unit identifiers, whereas `src/evaluator.c` scales only the 12 core units (`s`/`second`/`seconds`, `m`/`minute`/`minutes`, `h`/`hour`/`hours`, `d`/`day`/`days`).
4. **Terminology mapping target:** In `src/parser.c` (`impl_parse_terminology_decl`), when `IDENTIFIER` is followed by `->`, the right-hand side calls `parse_postfix_expr()`, not the narrower `terminology_ref` shown in `docs/grammar.md`.
5. **Nested `where`/`within` guard:** `src/parser.c` tracks `s_where_depth` so `comparison_expr` parses `[ where_clause ] [ within_clause ]` only when `s_where_depth == 0`. `docs/grammar.md` does not show this guard.
6. **Token reference snippets:** `docs/token_reference.md` shows `bind glucose_data = Labs.glucose` without `end bind` and omits standalone `for`, `alert level :`, and `suppress repeat_of :`. The C parser requires `end bind` and supports all three forms.

---

## 2. Grammar Conventions and EBNF

### 2.1 Metalanguage Symbols

This document uses the following notation for EBNF rules, BNF productions, and derivations:

| Symbol | Meaning |
| :--- | :--- |
| `::=` | Production definition ("is defined as"). |
| `\|` | Alternative choice between grammar patterns. |
| `[ ... ]` | Optional group (occurs zero or one time). |
| `{ ... }` | Repetition group (occurs zero or more times). |
| `<name>` | Non-terminal grammar symbol. |
| `"lexeme"` | Literal terminal symbol (keyword, operator, delimiter, or contextual word). |
| `UPPER_NAME` | Terminal token class (`IDENTIFIER`, `INT_LIT`, `FLOAT_LIT`, `STRING_LIT`, `EOF`). |
| `ε` | Empty string (zero tokens). |
| `=>_L` | One leftmost derivation step: expand the leftmost non-terminal. |
| `=>_R` | One rightmost derivation step: expand the rightmost non-terminal. |

### 2.2 Complete EBNF Grammar (from `src/parser.c`)

The EBNF grammar below transcribes every parsing function in `src/parser.c`.

```ebnf
<program>             ::= <rule_decl> { <rule_decl> } EOF

<rule_decl>           ::= "rule" IDENTIFIER [ ":" ] { <rule_element> } "end" "rule"

<rule_element>        ::= <intent_decl>
                        | <schedule_decl>
                        | <terminology_decl>
                        | <site_decl>
                        | <source_decl>
                        | <bind_decl>
                        | <let_decl>
                        | <event_trigger>
                        | <when_stmt>
                        | <for_decl>
                        | <action_stmt>
                        | <latest_query>

<intent_decl>         ::= "intent" [ ":" ] STRING_LIT

<schedule_decl>       ::= "schedule" [ ":" ] ( STRING_LIT | IDENTIFIER | <duration_expr> )

<site_decl>           ::= "site" [ ":" ] ( IDENTIFIER | STRING_LIT )

<source_decl>         ::= "source" [ ":" ] IDENTIFIER [ "->" IDENTIFIER ] [ "(" [ <argument_list> ] ")" ]

<terminology_decl>    ::= "terminology" [ ":" ]
                          ( <terminology_mapping> { <terminology_mapping> }
                          | IDENTIFIER [ <terminology_selector> ] [ STRING_LIT ] )

<terminology_mapping> ::= IDENTIFIER "->" <postfix_expr>

<terminology_selector>::= "(" [ <argument_list> ] ")"
                        | "[" <expression> "]"

<bind_decl>           ::= "bind" <site_decl> { <site_decl> | <source_decl> | <terminology_decl> } "end" "bind"
                        | "bind" IDENTIFIER [ ":=" | "=" | ":" | "->" ] <postfix_expr>
                          [ <where_clause> ] [ <within_clause> ] "end" "bind"

<for_decl>            ::= "for" IDENTIFIER [ ":" ] IDENTIFIER

<event_trigger>       ::= "when" IDENTIFIER "." <member_name> { "." <member_name> }

<let_decl>            ::= "let" IDENTIFIER ( ":=" | "=" ) <expression>

<when_stmt>           ::= "when" [ "for" IDENTIFIER ] <expression> [ ":" ]
                          "then" [ ":" ] <statement_in_branch> { <statement_in_branch> }
                          [ "otherwise" [ ":" ] <statement_in_branch> { <statement_in_branch> } ]
                          "end" "when"

<statement_in_branch> ::= <let_decl>
                        | <action_stmt>
                        | <when_stmt>

<action_stmt>         ::= <alert_stmt>
                        | <suppress_stmt>

<alert_stmt>          ::= "alert" [ ":" ] ( <alert_level> | <expression> { "," <expression> } )

<alert_level>         ::= "level" ":" ( IDENTIFIER | STRING_LIT )

<suppress_stmt>       ::= "suppress" [ ":" ]
                          ( <repeat_suppression>
                          | <within_clause>
                          | STRING_LIT
                          | IDENTIFIER
                          | <duration_expr> )

<repeat_suppression>  ::= "repeat_of" ":" IDENTIFIER [ <within_clause> ]

<expression>          ::= <or_expr>

<or_expr>             ::= <and_expr> { "or" <and_expr> }

<and_expr>            ::= <unary_expr> { "and" <unary_expr> }

<unary_expr>          ::= "not" <unary_expr>
                        | <comparison_expr>

<comparison_expr>     ::= <add_expr> [ <comp_op> <add_expr> ] [ <where_clause> ] [ <within_clause> ]

<comp_op>             ::= "==" | "!=" | ">" | ">=" | "<" | "<=" | "="

<add_expr>            ::= <mul_expr> { ( "+" | "-" ) <mul_expr> }

<mul_expr>            ::= <neg_expr> { ( "*" | "/" ) <neg_expr> }

<neg_expr>            ::= "-" <neg_expr>
                        | <postfix_expr>

<postfix_expr>        ::= <primary_expr> { <postfix_op> }

<postfix_op>          ::= "." <member_name>
                        | "->" <member_name>
                        | "[" <expression> "]"
                        | "(" [ <argument_list> ] ")"

<member_name>         ::= IDENTIFIER
                        | "latest"
                        | "source"
                        | "site"
                        | "schedule"
                        | "terminology"

<primary_expr>        ::= IDENTIFIER
                        | INT_LIT
                        | FLOAT_LIT
                        | STRING_LIT
                        | <latest_query>
                        | "(" <expression> ")"

<latest_query>        ::= "latest" IDENTIFIER <where_clause> <within_clause>

<where_clause>        ::= "where" <expression>

<within_clause>       ::= "within" <duration_expr> [ "before" "now" ]

<duration_expr>       ::= ( INT_LIT | FLOAT_LIT ) <time_unit>
                        | STRING_LIT
                        | IDENTIFIER

<time_unit>           ::= "s" | "sec" | "secs" | "second" | "seconds"
                        | "m" | "min" | "mins" | "minute" | "minutes"
                        | "h" | "hr" | "hrs" | "hour" | "hours"
                        | "d" | "day" | "days"
                        | "w" | "wk" | "wks" | "week" | "weeks"
                        | "month" | "months"
                        | "year" | "years"

<argument_list>       ::= <expression> { "," <expression> }
```

### 2.3 Disambiguation Rules, Limits, and AST Nodes

The parser in `src/parser.c` resolves every potential grammar overlap deterministically:

1. **Event trigger vs. conditional `when`:** When `TOKEN_KW_WHEN` starts a rule element, `is_event_trigger_ahead()` scans `when IDENTIFIER ("." <member_name>)+`. If the next token is `end` or starts another rule element, the parser chooses `<event_trigger>`. Otherwise it chooses `<when_stmt>`.
2. **Filter and window attachment (`s_where_depth`):** `<comparison_expr>` consumes trailing `<where_clause>` and `<within_clause>` only when `s_where_depth == 0`. Inside `<where_clause>`, the parser increments `s_where_depth`. This prevents `within` in `latest potassium where value > 5.5 within 24 hours` from binding to `value > 5.5`.
3. **Contextual lookahead:** Two-token lookahead disambiguates `terminology` mappings (`IDENTIFIER` followed by `->`), `alert level :` (`"level"` followed by `:`), and `suppress repeat_of :` (`"repeat_of"` followed by `:`).
4. **Block termination:** `consume_block_end()` requires `end rule`, `end bind`, or `end when`. A standalone `end` or a mismatched descriptor reports a syntax error.
5. **Recursion limit:** Recursive parser functions increment `parser->depth` and fail with `"Parser nesting limit exceeded"` above depth 256. Iterative loops in `parse_add_expr()` and `parse_mul_expr()` delegate depth checks to their recursive operands.
6. **AST node kinds (`include/ast.h`):** `parser_build_ast()` builds ordered span nodes for all 27 `AstKind` values (`AST_PROGRAM` through `AST_ACTION`). These cover rules, declarations, statements, clauses, and every expression tier (`AST_EXPRESSION`, `AST_OR`, `AST_AND`, `AST_UNARY`, `AST_COMPARISON`, `AST_ADD`, `AST_MUL`, `AST_POSTFIX`, `AST_PRIMARY`). A `bind site` block changes its `AST_BIND` node to `AST_SITE`.

### 2.4 Operator Precedence and Pure BNF Form for Derivations

The expression hierarchy places each operator level in its own non-terminal. Lower levels appear closer to `<primary_expr>` and bind tighter:

| Priority | Non-Terminal | Operators / Forms | Associativity |
| :- | :--- | :--- | :--- |
| 1 (Highest) | `<primary_expr>` | `IDENTIFIER`, literals, `<latest_query>`, `( <expression> )` | Grouping |
| 2 | `<postfix_expr>` | `.member`, `->member`, `[expr]`, `(args)` | Left-to-right |
| 3 | `<neg_expr>` | Unary `-` | Right-to-left |
| 4 | `<mul_expr>` | `*`, `/` | Left-to-right |
| 5 | `<add_expr>` | `+`, `-` | Left-to-right |
| 6 | `<comparison_expr>` | `==`, `!=`, `>`, `>=`, `<`, `<=`, `=` (plus optional `where`/`within`) | Non-associative |
| 7 | `<unary_expr>` | `not` | Right-to-left |
| 8 | `<and_expr>` | `and` | Left-to-right |
| 9 (Lowest) | `<or_expr>` | `or` | Left-to-right |

In `src/parser.c`, `while` loops implement `{ ... }` left-associatively. To write formal leftmost (`=>_L`) and rightmost (`=>_R`) derivations, we express each repetition with explicit left-recursive BNF rules:

```bnf
<or_expr>      ::= <or_expr> "or" <and_expr>         | <and_expr>
<and_expr>     ::= <and_expr> "and" <unary_expr>     | <unary_expr>
<unary_expr>   ::= "not" <unary_expr>                | <comparison_expr>
<add_expr>     ::= <add_expr> "+" <mul_expr>
                 | <add_expr> "-" <mul_expr>         | <mul_expr>
<mul_expr>     ::= <mul_expr> "*" <neg_expr>
                 | <mul_expr> "/" <neg_expr>         | <neg_expr>
<neg_expr>     ::= "-" <neg_expr>                    | <postfix_expr>
<postfix_expr> ::= <postfix_expr> <postfix_op>       | <primary_expr>
<expr_list>    ::= <expr_list> "," <expression>      | <expression>
<stmt_list>    ::= <stmt_list> <statement_in_branch> | <statement_in_branch>
<rule_body>    ::= <rule_body> <rule_element>        | <rule_element> | ε
<site_items>   ::= <site_items> <site_item>          | <site_item> | ε
<site_item>    ::= <site_decl> | <source_decl> | <terminology_decl>
<dot_chain>    ::= <dot_chain> "." <member_name>     | "." <member_name>
```

Because each operator level is stratified and each recursive rule grows on only one side, every valid token sequence has a single parse tree.

---

## 3. Derivations and Parse Trees (Unambiguity Proof)

A context-free grammar is unambiguous if every valid string has only one parse tree. If the leftmost derivation (`=>_L`) and the rightmost derivation (`=>_R`) produce the exact same parse tree for every construct and precedence tier, no structural ambiguity exists.

Each subsection below gives:
1. A valid HELIX example verified with `./build/native/helix --check`.
2. The exact BNF production rules used.
3. A complete step-by-step **Leftmost Derivation (`=>_L`)**.
4. A complete step-by-step **Rightmost Derivation (`=>_R`)**.
5. The **Unique Parse Tree** shared by both derivations.

---

### 3.1 Arithmetic Precedence and Unary Minus

**Target statement:**

```helix
rule ArithDemo:
    let x := 1 + 2 - 3 * -4 / 5
end rule
```

This derivation proves three precedence facts. Unary `-` binds tighter than `*` and `/`. Operators `*` and `/` bind tighter than `+` and `-`. Binary arithmetic operators associate left to right: `((1 + 2) - ((3 * (-4)) / 5))`.

**Production rules:**

```bnf
<let_decl>        ::= "let" IDENTIFIER ":=" <expression>
<expression>      ::= <or_expr>
<or_expr>         ::= <and_expr>
<and_expr>        ::= <unary_expr>
<unary_expr>      ::= <comparison_expr>
<comparison_expr> ::= <add_expr>
<add_expr>        ::= <add_expr> "+" <mul_expr> | <add_expr> "-" <mul_expr> | <mul_expr>
<mul_expr>        ::= <mul_expr> "*" <neg_expr> | <mul_expr> "/" <neg_expr> | <neg_expr>
<neg_expr>        ::= "-" <neg_expr> | <postfix_expr>
<postfix_expr>    ::= <primary_expr>
<primary_expr>    ::= INT_LIT
```

**Leftmost Derivation (`=>_L`):**

```text
     <let_decl>
=>_L let x := <expression>
=>_L let x := <or_expr>
=>_L let x := <and_expr>
=>_L let x := <unary_expr>
=>_L let x := <comparison_expr>
=>_L let x := <add_expr>
=>_L let x := <add_expr> - <mul_expr>
=>_L let x := <add_expr> + <mul_expr> - <mul_expr>
=>_L let x := <mul_expr> + <mul_expr> - <mul_expr>
=>_L let x := <neg_expr> + <mul_expr> - <mul_expr>
=>_L let x := <postfix_expr> + <mul_expr> - <mul_expr>
=>_L let x := <primary_expr> + <mul_expr> - <mul_expr>
=>_L let x := 1 + <mul_expr> - <mul_expr>
=>_L let x := 1 + <neg_expr> - <mul_expr>
=>_L let x := 1 + <postfix_expr> - <mul_expr>
=>_L let x := 1 + <primary_expr> - <mul_expr>
=>_L let x := 1 + 2 - <mul_expr>
=>_L let x := 1 + 2 - <mul_expr> / <neg_expr>
=>_L let x := 1 + 2 - <mul_expr> * <neg_expr> / <neg_expr>
=>_L let x := 1 + 2 - <neg_expr> * <neg_expr> / <neg_expr>
=>_L let x := 1 + 2 - <postfix_expr> * <neg_expr> / <neg_expr>
=>_L let x := 1 + 2 - <primary_expr> * <neg_expr> / <neg_expr>
=>_L let x := 1 + 2 - 3 * <neg_expr> / <neg_expr>
=>_L let x := 1 + 2 - 3 * - <neg_expr> / <neg_expr>
=>_L let x := 1 + 2 - 3 * - <postfix_expr> / <neg_expr>
=>_L let x := 1 + 2 - 3 * - <primary_expr> / <neg_expr>
=>_L let x := 1 + 2 - 3 * - 4 / <neg_expr>
=>_L let x := 1 + 2 - 3 * - 4 / <postfix_expr>
=>_L let x := 1 + 2 - 3 * - 4 / <primary_expr>
=>_L let x := 1 + 2 - 3 * - 4 / 5
```

**Rightmost Derivation (`=>_R`):**

```text
     <let_decl>
=>_R let x := <expression>
=>_R let x := <or_expr>
=>_R let x := <and_expr>
=>_R let x := <unary_expr>
=>_R let x := <comparison_expr>
=>_R let x := <add_expr>
=>_R let x := <add_expr> - <mul_expr>
=>_R let x := <add_expr> - <mul_expr> / <neg_expr>
=>_R let x := <add_expr> - <mul_expr> / <postfix_expr>
=>_R let x := <add_expr> - <mul_expr> / <primary_expr>
=>_R let x := <add_expr> - <mul_expr> / 5
=>_R let x := <add_expr> - <mul_expr> * <neg_expr> / 5
=>_R let x := <add_expr> - <mul_expr> * - <neg_expr> / 5
=>_R let x := <add_expr> - <mul_expr> * - <postfix_expr> / 5
=>_R let x := <add_expr> - <mul_expr> * - <primary_expr> / 5
=>_R let x := <add_expr> - <mul_expr> * - 4 / 5
=>_R let x := <add_expr> - <neg_expr> * - 4 / 5
=>_R let x := <add_expr> - <postfix_expr> * - 4 / 5
=>_R let x := <add_expr> - <primary_expr> * - 4 / 5
=>_R let x := <add_expr> - 3 * - 4 / 5
=>_R let x := <add_expr> + <mul_expr> - 3 * - 4 / 5
=>_R let x := <add_expr> + <neg_expr> - 3 * - 4 / 5
=>_R let x := <add_expr> + <postfix_expr> - 3 * - 4 / 5
=>_R let x := <add_expr> + <primary_expr> - 3 * - 4 / 5
=>_R let x := <add_expr> + 2 - 3 * - 4 / 5
=>_R let x := <mul_expr> + 2 - 3 * - 4 / 5
=>_R let x := <neg_expr> + 2 - 3 * - 4 / 5
=>_R let x := <postfix_expr> + 2 - 3 * - 4 / 5
=>_R let x := <primary_expr> + 2 - 3 * - 4 / 5
=>_R let x := 1 + 2 - 3 * - 4 / 5
```

**Unique Parse Tree:**

```text
<let_decl>
├── "let" (TOKEN_KW_LET)
├── x (TOKEN_IDENTIFIER)
├── ":=" (TOKEN_ASSIGN)
└── <expression>
    └── <or_expr>
        └── <and_expr>
            └── <unary_expr>
                └── <comparison_expr>
                    └── <add_expr>
                        ├── <add_expr>
                        │   ├── <add_expr>
                        │   │   └── <mul_expr> -> <neg_expr> -> <postfix_expr> -> <primary_expr> -> 1 (TOKEN_INT_LIT)
                        │   ├── "+" (TOKEN_PLUS)
                        │   └── <mul_expr> -> <neg_expr> -> <postfix_expr> -> <primary_expr> -> 2 (TOKEN_INT_LIT)
                        ├── "-" (TOKEN_MINUS)
                        └── <mul_expr>
                            ├── <mul_expr>
                            │   ├── <mul_expr> -> <neg_expr> -> <postfix_expr> -> <primary_expr> -> 3 (TOKEN_INT_LIT)
                            │   ├── "*" (TOKEN_STAR)
                            │   └── <neg_expr>
                            │       ├── "-" (TOKEN_MINUS)
                            │       └── <neg_expr> -> <postfix_expr> -> <primary_expr> -> 4 (TOKEN_INT_LIT)
                            ├── "/" (TOKEN_SLASH)
                            └── <neg_expr> -> <postfix_expr> -> <primary_expr> -> 5 (TOKEN_INT_LIT)
```

---

### 3.2 `let` Assignment with `=`, Float Literal, and Escaped String Literal

**Target statements:**

```helix
rule LiteralDemo:
    let temp = 37.5
    let msg = "A\nB\tC\rD\\E\"F"
end rule
```

The second statement exercises all five valid `TOKEN_STRING_LIT` escape sequences (`\n`, `\t`, `\r`, `\\`, `\"`).

**Production rules:**

```bnf
<let_decl>        ::= "let" IDENTIFIER "=" <expression>
<expression>      ::= <or_expr>
<or_expr>         ::= <and_expr>
<and_expr>        ::= <unary_expr>
<unary_expr>      ::= <comparison_expr>
<comparison_expr> ::= <add_expr>
<add_expr>        ::= <mul_expr>
<mul_expr>        ::= <neg_expr>
<neg_expr>        ::= <postfix_expr>
<postfix_expr>    ::= <primary_expr>
<primary_expr>    ::= FLOAT_LIT | STRING_LIT
```

#### 3.2.1 Float Assignment (`let temp = 37.5`)

**Leftmost Derivation (`=>_L`):**

```text
     <let_decl>
=>_L let temp = <expression>
=>_L let temp = <or_expr>
=>_L let temp = <and_expr>
=>_L let temp = <unary_expr>
=>_L let temp = <comparison_expr>
=>_L let temp = <add_expr>
=>_L let temp = <mul_expr>
=>_L let temp = <neg_expr>
=>_L let temp = <postfix_expr>
=>_L let temp = <primary_expr>
=>_L let temp = 37.5
```

**Rightmost Derivation (`=>_R`):**

Because each intermediate sentential form contains only one non-terminal, every `=>_R` step matches `=>_L`:

```text
     <let_decl>
=>_R let temp = <expression>
=>_R let temp = <or_expr>
=>_R let temp = <and_expr>
=>_R let temp = <unary_expr>
=>_R let temp = <comparison_expr>
=>_R let temp = <add_expr>
=>_R let temp = <mul_expr>
=>_R let temp = <neg_expr>
=>_R let temp = <postfix_expr>
=>_R let temp = <primary_expr>
=>_R let temp = 37.5
```

**Unique Parse Tree:**

```text
<let_decl>
├── "let" (TOKEN_KW_LET)
├── temp (TOKEN_IDENTIFIER)
├── "=" (TOKEN_EQUAL)
└── <expression> -> <or_expr> -> <and_expr> -> <unary_expr> -> <comparison_expr>
    └── <add_expr> -> <mul_expr> -> <neg_expr> -> <postfix_expr> -> <primary_expr>
        └── 37.5 (TOKEN_FLOAT_LIT)
```

#### 3.2.2 String Assignment with All Five Escapes (`let msg = "A\nB\tC\rD\\E\"F"`)

**Leftmost Derivation (`=>_L`):**

```text
     <let_decl>
=>_L let msg = <expression>
=>_L let msg = <or_expr>
=>_L let msg = <and_expr>
=>_L let msg = <unary_expr>
=>_L let msg = <comparison_expr>
=>_L let msg = <add_expr>
=>_L let msg = <mul_expr>
=>_L let msg = <neg_expr>
=>_L let msg = <postfix_expr>
=>_L let msg = <primary_expr>
=>_L let msg = "A\nB\tC\rD\\E\"F"
```

**Rightmost Derivation (`=>_R`):**

```text
     <let_decl>
=>_R let msg = <expression>
=>_R let msg = <or_expr>
=>_R let msg = <and_expr>
=>_R let msg = <unary_expr>
=>_R let msg = <comparison_expr>
=>_R let msg = <add_expr>
=>_R let msg = <mul_expr>
=>_R let msg = <neg_expr>
=>_R let msg = <postfix_expr>
=>_R let msg = <primary_expr>
=>_R let msg = "A\nB\tC\rD\\E\"F"
```

**Unique Parse Tree:**

```text
<let_decl>
├── "let" (TOKEN_KW_LET)
├── msg (TOKEN_IDENTIFIER)
├── "=" (TOKEN_EQUAL)
└── <expression> -> <or_expr> -> <and_expr> -> <unary_expr> -> <comparison_expr>
    └── <add_expr> -> <mul_expr> -> <neg_expr> -> <postfix_expr> -> <primary_expr>
        └── "A\nB\tC\rD\\E\"F" (TOKEN_STRING_LIT)
```

---

### 3.3 Data `bind` with `where` and `within ... before now`

**Target statement:**

```helix
rule BindDataDemo:
    bind hr = Vitals.rate where status == "final" within 30 minutes before now
    end bind
end rule
```

**Production rules:**

```bnf
<bind_decl>       ::= "bind" IDENTIFIER "=" <postfix_expr> <where_clause> <within_clause> "end" "bind"
<postfix_expr>    ::= <postfix_expr> <postfix_op> | <primary_expr>
<postfix_op>      ::= "." <member_name>
<member_name>     ::= IDENTIFIER
<where_clause>    ::= "where" <expression>
<within_clause>   ::= "within" <duration_expr> "before" "now"
<duration_expr>   ::= INT_LIT <time_unit>
<time_unit>       ::= "minutes"
<expression>      ::= <or_expr>
<or_expr>         ::= <and_expr>
<and_expr>        ::= <unary_expr>
<unary_expr>      ::= <comparison_expr>
<comparison_expr> ::= <add_expr> <comp_op> <add_expr>
<comp_op>         ::= "=="
<add_expr>        ::= <mul_expr>
<mul_expr>        ::= <neg_expr>
<neg_expr>        ::= <postfix_expr>
<primary_expr>    ::= IDENTIFIER | STRING_LIT
```

**Leftmost Derivation (`=>_L`):**

```text
     <bind_decl>
=>_L bind hr = <postfix_expr> <where_clause> <within_clause> end bind
=>_L bind hr = <postfix_expr> <postfix_op> <where_clause> <within_clause> end bind
=>_L bind hr = <primary_expr> <postfix_op> <where_clause> <within_clause> end bind
=>_L bind hr = Vitals <postfix_op> <where_clause> <within_clause> end bind
=>_L bind hr = Vitals . <member_name> <where_clause> <within_clause> end bind
=>_L bind hr = Vitals . rate <where_clause> <within_clause> end bind
=>_L bind hr = Vitals . rate where <expression> <within_clause> end bind
=>_L bind hr = Vitals . rate where <or_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where <and_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where <unary_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where <comparison_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where <add_expr> <comp_op> <add_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where <mul_expr> <comp_op> <add_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where <neg_expr> <comp_op> <add_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where <postfix_expr> <comp_op> <add_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where <primary_expr> <comp_op> <add_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where status <comp_op> <add_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where status == <add_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where status == <mul_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where status == <neg_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where status == <postfix_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where status == <primary_expr> <within_clause> end bind
=>_L bind hr = Vitals . rate where status == "final" <within_clause> end bind
=>_L bind hr = Vitals . rate where status == "final" within <duration_expr> before now end bind
=>_L bind hr = Vitals . rate where status == "final" within 30 <time_unit> before now end bind
=>_L bind hr = Vitals . rate where status == "final" within 30 minutes before now end bind
```

**Rightmost Derivation (`=>_R`):**

```text
     <bind_decl>
=>_R bind hr = <postfix_expr> <where_clause> <within_clause> end bind
=>_R bind hr = <postfix_expr> <where_clause> within <duration_expr> before now end bind
=>_R bind hr = <postfix_expr> <where_clause> within 30 <time_unit> before now end bind
=>_R bind hr = <postfix_expr> <where_clause> within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <expression> within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <or_expr> within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <and_expr> within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <unary_expr> within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <comparison_expr> within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <add_expr> <comp_op> <add_expr> within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <add_expr> <comp_op> <mul_expr> within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <add_expr> <comp_op> <neg_expr> within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <add_expr> <comp_op> <postfix_expr> within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <add_expr> <comp_op> <primary_expr> within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <add_expr> <comp_op> "final" within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <add_expr> == "final" within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <mul_expr> == "final" within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <neg_expr> == "final" within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <postfix_expr> == "final" within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where <primary_expr> == "final" within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> where status == "final" within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> <postfix_op> where status == "final" within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> . <member_name> where status == "final" within 30 minutes before now end bind
=>_R bind hr = <postfix_expr> . rate where status == "final" within 30 minutes before now end bind
=>_R bind hr = <primary_expr> . rate where status == "final" within 30 minutes before now end bind
=>_R bind hr = Vitals . rate where status == "final" within 30 minutes before now end bind
```

**Unique Parse Tree:**

```text
<bind_decl>
├── "bind" (TOKEN_KW_BIND)
├── hr (TOKEN_IDENTIFIER)
├── "=" (TOKEN_EQUAL)
├── <postfix_expr>
│   ├── <postfix_expr> -> <primary_expr> -> Vitals (TOKEN_IDENTIFIER)
│   └── <postfix_op>
│       ├── "." (TOKEN_DOT)
│       └── <member_name> -> rate (TOKEN_IDENTIFIER)
├── <where_clause>
│   ├── "where" (TOKEN_KW_WHERE)
│   └── <expression> -> <or_expr> -> <and_expr> -> <unary_expr> -> <comparison_expr>
│       ├── <add_expr> -> ... -> <primary_expr> -> status (TOKEN_IDENTIFIER)
│       ├── <comp_op> -> "==" (TOKEN_EQ)
│       └── <add_expr> -> ... -> <primary_expr> -> "final" (TOKEN_STRING_LIT)
├── <within_clause>
│   ├── "within" (TOKEN_KW_WITHIN)
│   ├── <duration_expr>
│   │   ├── 30 (TOKEN_INT_LIT)
│   │   └── <time_unit> -> minutes (TOKEN_IDENTIFIER)
│   ├── "before" (TOKEN_IDENTIFIER, contextual)
│   └── "now" (TOKEN_IDENTIFIER, contextual)
├── "end" (TOKEN_KW_END)
└── "bind" (TOKEN_KW_BIND)
```

---

### 3.4 Configuration `bind site` Block with `source` and `terminology`

**Target statement:**

```helix
rule BindSiteDemo:
    bind site "Hospital_B"
        source : EHR -> FHIR_R4("v4")
        terminology : potassium -> LOINC["serum potassium"]
        terminology : SNOMED("91302008")
    end bind
end rule
```

This derivation covers `bind site ... end bind`, `source` with `->` and `(...)`, `terminology` mapping with `->` and `[...]`, and direct `terminology` with `(...)`.

**Production rules:**

```bnf
<bind_decl>            ::= "bind" <site_decl> <site_items> "end" "bind"
<site_decl>            ::= "site" STRING_LIT
<site_items>           ::= <site_items> <site_item> | <site_item>
<site_item>            ::= <source_decl> | <terminology_decl>
<source_decl>          ::= "source" ":" IDENTIFIER "->" IDENTIFIER "(" <argument_list> ")"
<terminology_decl>     ::= "terminology" ":" <terminology_mapping>
                         | "terminology" ":" IDENTIFIER <terminology_selector>
<terminology_mapping>  ::= IDENTIFIER "->" <postfix_expr>
<terminology_selector> ::= "(" <argument_list> ")"
<argument_list>        ::= <expression>
<postfix_expr>         ::= <postfix_expr> <postfix_op> | <primary_expr>
<postfix_op>           ::= "[" <expression> "]"
<expression>           ::= <or_expr> -> ... -> <primary_expr> (single literal shorthand in steps below uses <expression> -> STRING_LIT chain)
<primary_expr>         ::= IDENTIFIER | STRING_LIT
```

*(Note: `<lit_expr>` stands for the 10-step single-literal expression chain `<expression>` through `<primary_expr>`. This avoids repeating ten identical single-child steps.)*

```bnf
<lit_expr> ::= STRING_LIT
```

**Leftmost Derivation (`=>_L`):**

```text
     <bind_decl>
=>_L bind <site_decl> <site_items> end bind
=>_L bind site "Hospital_B" <site_items> end bind
=>_L bind site "Hospital_B" <site_items> <site_item> end bind
=>_L bind site "Hospital_B" <site_items> <site_item> <site_item> end bind
=>_L bind site "Hospital_B" <site_item> <site_item> <site_item> end bind
=>_L bind site "Hospital_B" <source_decl> <site_item> <site_item> end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( <argument_list> ) <site_item> <site_item> end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( <lit_expr> ) <site_item> <site_item> end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) <site_item> <site_item> end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) <terminology_decl> <site_item> end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) terminology : <terminology_mapping> <site_item> end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) terminology : potassium -> <postfix_expr> <site_item> end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) terminology : potassium -> <postfix_expr> <postfix_op> <site_item> end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) terminology : potassium -> <primary_expr> <postfix_op> <site_item> end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) terminology : potassium -> LOINC <postfix_op> <site_item> end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) terminology : potassium -> LOINC [ <lit_expr> ] <site_item> end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) terminology : potassium -> LOINC [ "serum potassium" ] <site_item> end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) terminology : potassium -> LOINC [ "serum potassium" ] <terminology_decl> end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) terminology : potassium -> LOINC [ "serum potassium" ] terminology : SNOMED <terminology_selector> end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) terminology : potassium -> LOINC [ "serum potassium" ] terminology : SNOMED ( <argument_list> ) end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) terminology : potassium -> LOINC [ "serum potassium" ] terminology : SNOMED ( <lit_expr> ) end bind
=>_L bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) terminology : potassium -> LOINC [ "serum potassium" ] terminology : SNOMED ( "91302008" ) end bind
```

**Rightmost Derivation (`=>_R`):**

```text
     <bind_decl>
=>_R bind <site_decl> <site_items> end bind
=>_R bind <site_decl> <site_items> <site_item> end bind
=>_R bind <site_decl> <site_items> <terminology_decl> end bind
=>_R bind <site_decl> <site_items> terminology : SNOMED <terminology_selector> end bind
=>_R bind <site_decl> <site_items> terminology : SNOMED ( <argument_list> ) end bind
=>_R bind <site_decl> <site_items> terminology : SNOMED ( <lit_expr> ) end bind
=>_R bind <site_decl> <site_items> terminology : SNOMED ( "91302008" ) end bind
=>_R bind <site_decl> <site_items> <site_item> terminology : SNOMED ( "91302008" ) end bind
=>_R bind <site_decl> <site_items> <terminology_decl> terminology : SNOMED ( "91302008" ) end bind
=>_R bind <site_decl> <site_items> terminology : <terminology_mapping> terminology : SNOMED ( "91302008" ) end bind
=>_R bind <site_decl> <site_items> terminology : potassium -> <postfix_expr> terminology : SNOMED ( "91302008" ) end bind
=>_R bind <site_decl> <site_items> terminology : potassium -> <postfix_expr> <postfix_op> terminology : SNOMED ( "91302008" ) end bind
=>_R bind <site_decl> <site_items> terminology : potassium -> <postfix_expr> [ <lit_expr> ] terminology : SNOMED ( "91302008" ) end bind
=>_R bind <site_decl> <site_items> terminology : potassium -> <postfix_expr> [ "serum potassium" ] terminology : SNOMED ( "91302008" ) end bind
=>_R bind <site_decl> <site_items> terminology : potassium -> <primary_expr> [ "serum potassium" ] terminology : SNOMED ( "91302008" ) end bind
=>_R bind <site_decl> <site_items> terminology : potassium -> LOINC [ "serum potassium" ] terminology : SNOMED ( "91302008" ) end bind
=>_R bind <site_decl> <site_item> terminology : potassium -> LOINC [ "serum potassium" ] terminology : SNOMED ( "91302008" ) end bind
=>_R bind <site_decl> <source_decl> terminology : potassium -> LOINC [ "serum potassium" ] terminology : SNOMED ( "91302008" ) end bind
=>_R bind <site_decl> source : EHR -> FHIR_R4 ( <argument_list> ) terminology : potassium -> LOINC [ "serum potassium" ] terminology : SNOMED ( "91302008" ) end bind
=>_R bind <site_decl> source : EHR -> FHIR_R4 ( <lit_expr> ) terminology : potassium -> LOINC [ "serum potassium" ] terminology : SNOMED ( "91302008" ) end bind
=>_R bind <site_decl> source : EHR -> FHIR_R4 ( "v4" ) terminology : potassium -> LOINC [ "serum potassium" ] terminology : SNOMED ( "91302008" ) end bind
=>_R bind site "Hospital_B" source : EHR -> FHIR_R4 ( "v4" ) terminology : potassium -> LOINC [ "serum potassium" ] terminology : SNOMED ( "91302008" ) end bind
```

**Unique Parse Tree:**

```text
<bind_decl>
├── "bind" (TOKEN_KW_BIND)
├── <site_decl>
│   ├── "site" (TOKEN_KW_SITE)
│   └── "Hospital_B" (TOKEN_STRING_LIT)
├── <site_items>
│   ├── <site_items>
│   │   ├── <site_items>
│   │   │   └── <site_item> -> <source_decl>
│   │   │       ├── "source" (TOKEN_KW_SOURCE)
│   │   │       ├── ":" (TOKEN_COLON)
│   │   │       ├── EHR (TOKEN_IDENTIFIER)
│   │   │       ├── "->" (TOKEN_ARROW)
│   │   │       ├── FHIR_R4 (TOKEN_IDENTIFIER)
│   │   │       ├── "(" (TOKEN_LPAREN)
│   │   │       ├── <argument_list> -> <expression> -> ... -> "v4" (TOKEN_STRING_LIT)
│   │   │       └── ")" (TOKEN_RPAREN)
│   │   └── <site_item> -> <terminology_decl>
│   │       ├── "terminology" (TOKEN_KW_TERMINOLOGY)
│   │       ├── ":" (TOKEN_COLON)
│   │       └── <terminology_mapping>
│   │           ├── potassium (TOKEN_IDENTIFIER)
│   │           ├── "->" (TOKEN_ARROW)
│   │           └── <postfix_expr>
│   │               ├── <postfix_expr> -> <primary_expr> -> LOINC (TOKEN_IDENTIFIER)
│   │               └── <postfix_op>
│   │                   ├── "[" (TOKEN_LBRACKET)
│   │                   ├── <expression> -> ... -> "serum potassium" (TOKEN_STRING_LIT)
│   │                   └── "]" (TOKEN_RBRACKET)
│   └── <site_item> -> <terminology_decl>
│       ├── "terminology" (TOKEN_KW_TERMINOLOGY)
│       ├── ":" (TOKEN_COLON)
│       ├── SNOMED (TOKEN_IDENTIFIER)
│       └── <terminology_selector>
│           ├── "(" (TOKEN_LPAREN)
│           ├── <argument_list> -> <expression> -> ... -> "91302008" (TOKEN_STRING_LIT)
│           └── ")" (TOKEN_RPAREN)
├── "end" (TOKEN_KW_END)
└── "bind" (TOKEN_KW_BIND)
```

---

### 3.5 `when ... then ... otherwise ... end when`, Logical Precedence, Comparisons, and Contextual Members

This section proves the unambiguity of `when` statements and boolean precedence (`not` > `and` > `or`). It also covers grouping `(...)`, all seven comparison operators (`==`, `!=`, `<`, `<=`, `>`, `>=`, `=`), and all five contextual member names (`.latest`, `.source`, `.site`, `.schedule`, `.terminology`).

#### 3.5.1 `when ... then ... otherwise ... end when` with `for`, `or`, `and`, `not`, `(...)`, `.latest`, `<`, `>`, `>=`

**Target statement:**

```helix
rule WhenLogicDemo:
    when for patient not (a.latest < 10 or b.latest > 20) and c.latest >= 5:
    then:
        let ok := 1
    otherwise:
        let ok := 0
    end when
end rule
```

**Production rules:**

```bnf
<when_stmt>           ::= "when" "for" IDENTIFIER <expression> ":"
                          "then" ":" <stmt_list>
                          "otherwise" ":" <stmt_list>
                          "end" "when"
<stmt_list>           ::= <statement_in_branch>
<statement_in_branch> ::= <let_decl>
<let_decl>            ::= "let" IDENTIFIER ":=" <int_expr>
<int_expr>            ::= INT_LIT
<expression>          ::= <or_expr>
<or_expr>             ::= <or_expr> "or" <and_expr> | <and_expr>
<and_expr>            ::= <and_expr> "and" <unary_expr> | <unary_expr>
<unary_expr>          ::= "not" <unary_expr> | <comparison_expr>
<comparison_expr>     ::= <add_expr> <comp_op> <add_expr> | <add_expr>
<comp_op>             ::= "<" | ">" | ">="
<add_expr>            ::= <postfix_expr>
<postfix_expr>        ::= <postfix_expr> <postfix_op> | <primary_expr>
<postfix_op>          ::= "." <member_name>
<member_name>         ::= "latest"
<primary_expr>        ::= IDENTIFIER | INT_LIT | "(" <expression> ")"
```

*(Note: `<add_expr> ::= <postfix_expr>` skips the pass-through `<mul_expr>` and `<neg_expr>` levels already proved in Section 3.1.)*

**Leftmost Derivation (`=>_L`):**

```text
     <when_stmt>
=>_L when for patient <expression> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient <or_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient <and_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient <and_expr> and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient <unary_expr> and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not <unary_expr> and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not <comparison_expr> and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not <add_expr> and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not <postfix_expr> and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not <primary_expr> and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( <expression> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( <or_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( <or_expr> or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( <and_expr> or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( <unary_expr> or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( <comparison_expr> or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( <add_expr> <comp_op> <add_expr> or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( <postfix_expr> <comp_op> <add_expr> or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( <postfix_expr> <postfix_op> <comp_op> <add_expr> or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( <primary_expr> <postfix_op> <comp_op> <add_expr> or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a <postfix_op> <comp_op> <add_expr> or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . <member_name> <comp_op> <add_expr> or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest <comp_op> <add_expr> or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < <add_expr> or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < <postfix_expr> or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < <primary_expr> or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or <and_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or <unary_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or <comparison_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or <add_expr> <comp_op> <add_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or <postfix_expr> <comp_op> <add_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or <postfix_expr> <postfix_op> <comp_op> <add_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or <primary_expr> <postfix_op> <comp_op> <add_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b <postfix_op> <comp_op> <add_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . <member_name> <comp_op> <add_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest <comp_op> <add_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > <add_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > <postfix_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > <primary_expr> ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and <unary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and <comparison_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and <add_expr> <comp_op> <add_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and <postfix_expr> <comp_op> <add_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and <postfix_expr> <postfix_op> <comp_op> <add_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and <primary_expr> <postfix_op> <comp_op> <add_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c <postfix_op> <comp_op> <add_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c . <member_name> <comp_op> <add_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c . latest <comp_op> <add_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c . latest >= <add_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c . latest >= <postfix_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c . latest >= <primary_expr> : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c . latest >= 5 : then : <stmt_list> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c . latest >= 5 : then : <statement_in_branch> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c . latest >= 5 : then : <let_decl> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c . latest >= 5 : then : let ok := <int_expr> otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : <stmt_list> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : <statement_in_branch> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : <let_decl> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := <int_expr> end when
=>_L when for patient not ( a . latest < 10 or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
```

**Rightmost Derivation (`=>_R`):**

```text
     <when_stmt>
=>_R when for patient <expression> : then : <stmt_list> otherwise : <stmt_list> end when
=>_R when for patient <expression> : then : <stmt_list> otherwise : <statement_in_branch> end when
=>_R when for patient <expression> : then : <stmt_list> otherwise : <let_decl> end when
=>_R when for patient <expression> : then : <stmt_list> otherwise : let ok := <int_expr> end when
=>_R when for patient <expression> : then : <stmt_list> otherwise : let ok := 0 end when
=>_R when for patient <expression> : then : <statement_in_branch> otherwise : let ok := 0 end when
=>_R when for patient <expression> : then : <let_decl> otherwise : let ok := 0 end when
=>_R when for patient <expression> : then : let ok := <int_expr> otherwise : let ok := 0 end when
=>_R when for patient <expression> : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <or_expr> : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <and_expr> : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <and_expr> and <unary_expr> : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <and_expr> and <comparison_expr> : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <and_expr> and <add_expr> <comp_op> <add_expr> : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <and_expr> and <add_expr> <comp_op> <postfix_expr> : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <and_expr> and <add_expr> <comp_op> <primary_expr> : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <and_expr> and <add_expr> <comp_op> 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <and_expr> and <add_expr> >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <and_expr> and <postfix_expr> >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <and_expr> and <postfix_expr> <postfix_op> >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <and_expr> and <postfix_expr> . <member_name> >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <and_expr> and <postfix_expr> . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <and_expr> and <primary_expr> . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <and_expr> and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient <unary_expr> and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not <unary_expr> and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not <comparison_expr> and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not <add_expr> and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not <postfix_expr> and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not <primary_expr> and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <expression> ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> or <and_expr> ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> or <unary_expr> ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> or <comparison_expr> ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> or <add_expr> <comp_op> <add_expr> ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> or <add_expr> <comp_op> <postfix_expr> ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> or <add_expr> <comp_op> <primary_expr> ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> or <add_expr> <comp_op> 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> or <add_expr> > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> or <postfix_expr> > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> or <postfix_expr> <postfix_op> > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> or <postfix_expr> . <member_name> > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> or <postfix_expr> . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> or <primary_expr> . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <or_expr> or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <and_expr> or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <unary_expr> or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <comparison_expr> or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <add_expr> <comp_op> <add_expr> or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <add_expr> <comp_op> <postfix_expr> or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <add_expr> <comp_op> <primary_expr> or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <add_expr> <comp_op> 10 or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <add_expr> < 10 or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <postfix_expr> < 10 or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <postfix_expr> <postfix_op> < 10 or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <postfix_expr> . <member_name> < 10 or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <postfix_expr> . latest < 10 or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( <primary_expr> . latest < 10 or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
=>_R when for patient not ( a . latest < 10 or b . latest > 20 ) and c . latest >= 5 : then : let ok := 1 otherwise : let ok := 0 end when
```

**Unique Parse Tree:**

```text
<when_stmt>
├── "when" (TOKEN_KW_WHEN)
├── "for" (TOKEN_KW_FOR)
├── patient (TOKEN_IDENTIFIER)
├── <expression> -> <or_expr> -> <and_expr>
│   ├── <and_expr> -> <unary_expr>
│   │   ├── "not" (TOKEN_KW_NOT)
│   │   └── <unary_expr> -> <comparison_expr> -> <add_expr> -> <postfix_expr> -> <primary_expr>
│   │       ├── "(" (TOKEN_LPAREN)
│   │       ├── <expression> -> <or_expr>
│   │       │   ├── <or_expr> -> <and_expr> -> <unary_expr> -> <comparison_expr>
│   │       │   │   ├── <add_expr> -> <postfix_expr>
│   │       │   │   │   ├── <postfix_expr> -> <primary_expr> -> a (TOKEN_IDENTIFIER)
│   │       │   │   │   └── <postfix_op> -> "." (TOKEN_DOT), <member_name> -> "latest" (TOKEN_KW_LATEST)
│   │       │   │   ├── <comp_op> -> "<" (TOKEN_LT)
│   │       │   │   └── <add_expr> -> <postfix_expr> -> <primary_expr> -> 10 (TOKEN_INT_LIT)
│   │       │   ├── "or" (TOKEN_KW_OR)
│   │       │   └── <and_expr> -> <unary_expr> -> <comparison_expr>
│   │       │       ├── <add_expr> -> <postfix_expr>
│   │       │       │   ├── <postfix_expr> -> <primary_expr> -> b (TOKEN_IDENTIFIER)
│   │       │       │   └── <postfix_op> -> "." (TOKEN_DOT), <member_name> -> "latest" (TOKEN_KW_LATEST)
│   │       │       ├── <comp_op> -> ">" (TOKEN_GT)
│   │       │       └── <add_expr> -> <postfix_expr> -> <primary_expr> -> 20 (TOKEN_INT_LIT)
│   │       └── ")" (TOKEN_RPAREN)
│   ├── "and" (TOKEN_KW_AND)
│   └── <unary_expr> -> <comparison_expr>
│       ├── <add_expr> -> <postfix_expr>
│       │   ├── <postfix_expr> -> <primary_expr> -> c (TOKEN_IDENTIFIER)
│       │   └── <postfix_op> -> "." (TOKEN_DOT), <member_name> -> "latest" (TOKEN_KW_LATEST)
│       ├── <comp_op> -> ">=" (TOKEN_GTE)
│       └── <add_expr> -> <postfix_expr> -> <primary_expr> -> 5 (TOKEN_INT_LIT)
├── ":" (TOKEN_COLON)
├── "then" (TOKEN_KW_THEN)
├── ":" (TOKEN_COLON)
├── <stmt_list> -> <statement_in_branch> -> <let_decl>
│   ├── "let" (TOKEN_KW_LET)
│   ├── ok (TOKEN_IDENTIFIER)
│   ├── ":=" (TOKEN_ASSIGN)
│   └── <expression> -> ... -> 1 (TOKEN_INT_LIT)
├── "otherwise" (TOKEN_KW_OTHERWISE)
├── ":" (TOKEN_COLON)
├── <stmt_list> -> <statement_in_branch> -> <let_decl>
│   ├── "let" (TOKEN_KW_LET)
│   ├── ok (TOKEN_IDENTIFIER)
│   ├── ":=" (TOKEN_ASSIGN)
│   └── <expression> -> ... -> 0 (TOKEN_INT_LIT)
├── "end" (TOKEN_KW_END)
└── "when" (TOKEN_KW_WHEN)
```

#### 3.5.2 Comparisons (`==`, `!=`, `<=`, `=`) and Contextual Members (`.source`, `.site`, `.schedule`, `.terminology`)

**Target condition:**

```helix
rule CompMembersDemo:
    when x.source == "EHR" and y.site != "ED" and z.schedule <= 10 and w.terminology = "LOINC":
    then:
        let ok := 1
    end when
end rule
```

**Production rules (for the condition `<and_expr>`):**

```bnf
<and_expr>        ::= <and_expr> "and" <unary_expr> | <unary_expr>
<unary_expr>      ::= <comparison_expr>
<comparison_expr> ::= <postfix_expr> <comp_op> <primary_expr>
<comp_op>         ::= "==" | "!=" | "<=" | "="
<postfix_expr>    ::= <primary_expr> "." <member_name>
<member_name>     ::= "source" | "site" | "schedule" | "terminology"
<primary_expr>    ::= IDENTIFIER | INT_LIT | STRING_LIT
```

*(Note: `<comparison_expr>` uses `<postfix_expr>` on the left and `<primary_expr>` on the right. This is a compact form of the single-child `<add_expr> -> <mul_expr> -> <neg_expr>` chain from Section 3.1.)*

**Leftmost Derivation (`=>_L`):**

```text
     <and_expr>
=>_L <and_expr> and <unary_expr>
=>_L <and_expr> and <unary_expr> and <unary_expr>
=>_L <and_expr> and <unary_expr> and <unary_expr> and <unary_expr>
=>_L <unary_expr> and <unary_expr> and <unary_expr> and <unary_expr>
=>_L <comparison_expr> and <unary_expr> and <unary_expr> and <unary_expr>
=>_L <postfix_expr> <comp_op> <primary_expr> and <unary_expr> and <unary_expr> and <unary_expr>
=>_L <primary_expr> . <member_name> <comp_op> <primary_expr> and <unary_expr> and <unary_expr> and <unary_expr>
=>_L x . <member_name> <comp_op> <primary_expr> and <unary_expr> and <unary_expr> and <unary_expr>
=>_L x . source <comp_op> <primary_expr> and <unary_expr> and <unary_expr> and <unary_expr>
=>_L x . source == <primary_expr> and <unary_expr> and <unary_expr> and <unary_expr>
=>_L x . source == "EHR" and <unary_expr> and <unary_expr> and <unary_expr>
=>_L x . source == "EHR" and <comparison_expr> and <unary_expr> and <unary_expr>
=>_L x . source == "EHR" and <postfix_expr> <comp_op> <primary_expr> and <unary_expr> and <unary_expr>
=>_L x . source == "EHR" and <primary_expr> . <member_name> <comp_op> <primary_expr> and <unary_expr> and <unary_expr>
=>_L x . source == "EHR" and y . <member_name> <comp_op> <primary_expr> and <unary_expr> and <unary_expr>
=>_L x . source == "EHR" and y . site <comp_op> <primary_expr> and <unary_expr> and <unary_expr>
=>_L x . source == "EHR" and y . site != <primary_expr> and <unary_expr> and <unary_expr>
=>_L x . source == "EHR" and y . site != "ED" and <unary_expr> and <unary_expr>
=>_L x . source == "EHR" and y . site != "ED" and <comparison_expr> and <unary_expr>
=>_L x . source == "EHR" and y . site != "ED" and <postfix_expr> <comp_op> <primary_expr> and <unary_expr>
=>_L x . source == "EHR" and y . site != "ED" and <primary_expr> . <member_name> <comp_op> <primary_expr> and <unary_expr>
=>_L x . source == "EHR" and y . site != "ED" and z . <member_name> <comp_op> <primary_expr> and <unary_expr>
=>_L x . source == "EHR" and y . site != "ED" and z . schedule <comp_op> <primary_expr> and <unary_expr>
=>_L x . source == "EHR" and y . site != "ED" and z . schedule <= <primary_expr> and <unary_expr>
=>_L x . source == "EHR" and y . site != "ED" and z . schedule <= 10 and <unary_expr>
=>_L x . source == "EHR" and y . site != "ED" and z . schedule <= 10 and <comparison_expr>
=>_L x . source == "EHR" and y . site != "ED" and z . schedule <= 10 and <postfix_expr> <comp_op> <primary_expr>
=>_L x . source == "EHR" and y . site != "ED" and z . schedule <= 10 and <primary_expr> . <member_name> <comp_op> <primary_expr>
=>_L x . source == "EHR" and y . site != "ED" and z . schedule <= 10 and w . <member_name> <comp_op> <primary_expr>
=>_L x . source == "EHR" and y . site != "ED" and z . schedule <= 10 and w . terminology <comp_op> <primary_expr>
=>_L x . source == "EHR" and y . site != "ED" and z . schedule <= 10 and w . terminology = <primary_expr>
=>_L x . source == "EHR" and y . site != "ED" and z . schedule <= 10 and w . terminology = "LOINC"
```

**Rightmost Derivation (`=>_R`):**

```text
     <and_expr>
=>_R <and_expr> and <unary_expr>
=>_R <and_expr> and <comparison_expr>
=>_R <and_expr> and <postfix_expr> <comp_op> <primary_expr>
=>_R <and_expr> and <postfix_expr> <comp_op> "LOINC"
=>_R <and_expr> and <postfix_expr> = "LOINC"
=>_R <and_expr> and <primary_expr> . <member_name> = "LOINC"
=>_R <and_expr> and <primary_expr> . terminology = "LOINC"
=>_R <and_expr> and w . terminology = "LOINC"
=>_R <and_expr> and <unary_expr> and w . terminology = "LOINC"
=>_R <and_expr> and <comparison_expr> and w . terminology = "LOINC"
=>_R <and_expr> and <postfix_expr> <comp_op> <primary_expr> and w . terminology = "LOINC"
=>_R <and_expr> and <postfix_expr> <comp_op> 10 and w . terminology = "LOINC"
=>_R <and_expr> and <postfix_expr> <= 10 and w . terminology = "LOINC"
=>_R <and_expr> and <primary_expr> . <member_name> <= 10 and w . terminology = "LOINC"
=>_R <and_expr> and <primary_expr> . schedule <= 10 and w . terminology = "LOINC"
=>_R <and_expr> and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <and_expr> and <unary_expr> and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <and_expr> and <comparison_expr> and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <and_expr> and <postfix_expr> <comp_op> <primary_expr> and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <and_expr> and <postfix_expr> <comp_op> "ED" and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <and_expr> and <postfix_expr> != "ED" and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <and_expr> and <primary_expr> . <member_name> != "ED" and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <and_expr> and <primary_expr> . site != "ED" and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <and_expr> and y . site != "ED" and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <unary_expr> and y . site != "ED" and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <comparison_expr> and y . site != "ED" and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <postfix_expr> <comp_op> <primary_expr> and y . site != "ED" and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <postfix_expr> <comp_op> "EHR" and y . site != "ED" and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <postfix_expr> == "EHR" and y . site != "ED" and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <primary_expr> . <member_name> == "EHR" and y . site != "ED" and z . schedule <= 10 and w . terminology = "LOINC"
=>_R <primary_expr> . source == "EHR" and y . site != "ED" and z . schedule <= 10 and w . terminology = "LOINC"
=>_R x . source == "EHR" and y . site != "ED" and z . schedule <= 10 and w . terminology = "LOINC"
```

**Unique Parse Tree:**

```text
<and_expr>
├── <and_expr>
│   ├── <and_expr>
│   │   ├── <and_expr> -> <unary_expr> -> <comparison_expr>
│   │   │   ├── <postfix_expr> -> x (TOKEN_IDENTIFIER), "." (TOKEN_DOT), <member_name> -> "source" (TOKEN_KW_SOURCE)
│   │   │   ├── <comp_op> -> "==" (TOKEN_EQ)
│   │   │   └── <primary_expr> -> "EHR" (TOKEN_STRING_LIT)
│   │   ├── "and" (TOKEN_KW_AND)
│   │   └── <unary_expr> -> <comparison_expr>
│   │       ├── <postfix_expr> -> y (TOKEN_IDENTIFIER), "." (TOKEN_DOT), <member_name> -> "site" (TOKEN_KW_SITE)
│   │       ├── <comp_op> -> "!=" (TOKEN_NEQ)
│   │       └── <primary_expr> -> "ED" (TOKEN_STRING_LIT)
│   ├── "and" (TOKEN_KW_AND)
│   └── <unary_expr> -> <comparison_expr>
│       ├── <postfix_expr> -> z (TOKEN_IDENTIFIER), "." (TOKEN_DOT), <member_name> -> "schedule" (TOKEN_KW_SCHEDULE)
│       ├── <comp_op> -> "<=" (TOKEN_LTE)
│       └── <primary_expr> -> 10 (TOKEN_INT_LIT)
├── "and" (TOKEN_KW_AND)
└── <unary_expr> -> <comparison_expr>
    ├── <postfix_expr> -> w (TOKEN_IDENTIFIER), "." (TOKEN_DOT), <member_name> -> "terminology" (TOKEN_KW_TERMINOLOGY)
    ├── <comp_op> -> "=" (TOKEN_EQUAL)
    └── <primary_expr> -> "LOINC" (TOKEN_STRING_LIT)
```

---

### 3.6 `latest` Observation Query

**Target statement:**

```helix
rule LatestDemo:
    latest potassium where value > 5.5 within 24 hours before now
end rule
```

Inside `<where_clause>`, the parser sets `s_where_depth = 1`. Therefore, `within 24 hours before now` attaches directly to `<latest_query>` and cannot attach to `value > 5.5`.

**Production rules:**

```bnf
<latest_query>    ::= "latest" IDENTIFIER <where_clause> <within_clause>
<where_clause>    ::= "where" <expression>
<within_clause>   ::= "within" <duration_expr> "before" "now"
<duration_expr>   ::= INT_LIT <time_unit>
<time_unit>       ::= "hours"
<expression>      ::= <or_expr>
<or_expr>         ::= <and_expr>
<and_expr>        ::= <unary_expr>
<unary_expr>      ::= <comparison_expr>
<comparison_expr> ::= <add_expr> <comp_op> <add_expr>
<comp_op>         ::= ">"
<add_expr>        ::= <primary_expr>
<primary_expr>    ::= IDENTIFIER | FLOAT_LIT
```

**Leftmost Derivation (`=>_L`):**

```text
     <latest_query>
=>_L latest potassium <where_clause> <within_clause>
=>_L latest potassium where <expression> <within_clause>
=>_L latest potassium where <or_expr> <within_clause>
=>_L latest potassium where <and_expr> <within_clause>
=>_L latest potassium where <unary_expr> <within_clause>
=>_L latest potassium where <comparison_expr> <within_clause>
=>_L latest potassium where <add_expr> <comp_op> <add_expr> <within_clause>
=>_L latest potassium where <primary_expr> <comp_op> <add_expr> <within_clause>
=>_L latest potassium where value <comp_op> <add_expr> <within_clause>
=>_L latest potassium where value > <add_expr> <within_clause>
=>_L latest potassium where value > <primary_expr> <within_clause>
=>_L latest potassium where value > 5.5 <within_clause>
=>_L latest potassium where value > 5.5 within <duration_expr> before now
=>_L latest potassium where value > 5.5 within 24 <time_unit> before now
=>_L latest potassium where value > 5.5 within 24 hours before now
```

**Rightmost Derivation (`=>_R`):**

```text
     <latest_query>
=>_R latest potassium <where_clause> <within_clause>
=>_R latest potassium <where_clause> within <duration_expr> before now
=>_R latest potassium <where_clause> within 24 <time_unit> before now
=>_R latest potassium <where_clause> within 24 hours before now
=>_R latest potassium where <expression> within 24 hours before now
=>_R latest potassium where <or_expr> within 24 hours before now
=>_R latest potassium where <and_expr> within 24 hours before now
=>_R latest potassium where <unary_expr> within 24 hours before now
=>_R latest potassium where <comparison_expr> within 24 hours before now
=>_R latest potassium where <add_expr> <comp_op> <add_expr> within 24 hours before now
=>_R latest potassium where <add_expr> <comp_op> <primary_expr> within 24 hours before now
=>_R latest potassium where <add_expr> <comp_op> 5.5 within 24 hours before now
=>_R latest potassium where <add_expr> > 5.5 within 24 hours before now
=>_R latest potassium where <primary_expr> > 5.5 within 24 hours before now
=>_R latest potassium where value > 5.5 within 24 hours before now
```

**Unique Parse Tree:**

```text
<latest_query>
├── "latest" (TOKEN_KW_LATEST)
├── potassium (TOKEN_IDENTIFIER)
├── <where_clause>
│   ├── "where" (TOKEN_KW_WHERE)
│   └── <expression> -> <or_expr> -> <and_expr> -> <unary_expr> -> <comparison_expr>
│       ├── <add_expr> -> ... -> <primary_expr> -> value (TOKEN_IDENTIFIER)
│       ├── <comp_op> -> ">" (TOKEN_GT)
│       └── <add_expr> -> ... -> <primary_expr> -> 5.5 (TOKEN_FLOAT_LIT)
└── <within_clause>
    ├── "within" (TOKEN_KW_WITHIN)
    ├── <duration_expr>
    │   ├── 24 (TOKEN_INT_LIT)
    │   └── <time_unit> -> hours (TOKEN_IDENTIFIER)
    ├── "before" (TOKEN_IDENTIFIER, contextual)
    └── "now" (TOKEN_IDENTIFIER, contextual)
```

---

### 3.7 `alert` Statements (Multiple Arguments and `alert level : ...`)

**Target statements:**

```helix
rule AlertDemo:
    alert : "High K", value
    alert level : interruptive
end rule
```

**Production rules:**

```bnf
<action_stmt>  ::= <alert_stmt>
<alert_stmt>   ::= "alert" ":" <expr_list> | "alert" <alert_level>
<alert_level>  ::= "level" ":" IDENTIFIER
<expr_list>    ::= <expr_list> "," <expression> | <expression>
<expression>   ::= <primary_expr>
<primary_expr> ::= STRING_LIT | IDENTIFIER
```

#### 3.7.1 Multi-Argument Alert (`alert : "High K", value`)

**Leftmost Derivation (`=>_L`):**

```text
     <action_stmt>
=>_L <alert_stmt>
=>_L alert : <expr_list>
=>_L alert : <expr_list> , <expression>
=>_L alert : <expression> , <expression>
=>_L alert : <primary_expr> , <expression>
=>_L alert : "High K" , <expression>
=>_L alert : "High K" , <primary_expr>
=>_L alert : "High K" , value
```

**Rightmost Derivation (`=>_R`):**

```text
     <action_stmt>
=>_R <alert_stmt>
=>_R alert : <expr_list>
=>_R alert : <expr_list> , <expression>
=>_R alert : <expr_list> , <primary_expr>
=>_R alert : <expr_list> , value
=>_R alert : <expression> , value
=>_R alert : <primary_expr> , value
=>_R alert : "High K" , value
```

**Unique Parse Tree:**

```text
<action_stmt>
└── <alert_stmt>
    ├── "alert" (TOKEN_KW_ALERT)
    ├── ":" (TOKEN_COLON)
    └── <expr_list>
        ├── <expr_list> -> <expression> -> ... -> <primary_expr> -> "High K" (TOKEN_STRING_LIT)
        ├── "," (TOKEN_COMMA)
        └── <expression> -> ... -> <primary_expr> -> value (TOKEN_IDENTIFIER)
```

#### 3.7.2 Alert Level (`alert level : interruptive`)

**Leftmost Derivation (`=>_L`):**

```text
     <action_stmt>
=>_L <alert_stmt>
=>_L alert <alert_level>
=>_L alert level : interruptive
```

**Rightmost Derivation (`=>_R`):**

```text
     <action_stmt>
=>_R <alert_stmt>
=>_R alert <alert_level>
=>_R alert level : interruptive
```

**Unique Parse Tree:**

```text
<action_stmt>
└── <alert_stmt>
    ├── "alert" (TOKEN_KW_ALERT)
    └── <alert_level>
        ├── "level" (TOKEN_IDENTIFIER, contextual)
        ├── ":" (TOKEN_COLON)
        └── interruptive (TOKEN_IDENTIFIER)
```

---

### 3.8 `suppress` Statements (`within` and `repeat_of : ...`)

**Target statements:**

```helix
rule SuppressDemo:
    suppress : within 6 hours
    suppress repeat_of : Hyperkalemia_Alert within 4 hours
end rule
```

**Production rules:**

```bnf
<action_stmt>        ::= <suppress_stmt>
<suppress_stmt>      ::= "suppress" ":" <within_clause>
                       | "suppress" <repeat_suppression>
<repeat_suppression> ::= "repeat_of" ":" IDENTIFIER <within_clause>
<within_clause>      ::= "within" <duration_expr>
<duration_expr>      ::= INT_LIT <time_unit>
<time_unit>          ::= "hours"
```

#### 3.8.1 Window Suppression (`suppress : within 6 hours`)

**Leftmost Derivation (`=>_L`):**

```text
     <action_stmt>
=>_L <suppress_stmt>
=>_L suppress : <within_clause>
=>_L suppress : within <duration_expr>
=>_L suppress : within 6 <time_unit>
=>_L suppress : within 6 hours
```

**Rightmost Derivation (`=>_R`):**

```text
     <action_stmt>
=>_R <suppress_stmt>
=>_R suppress : <within_clause>
=>_R suppress : within <duration_expr>
=>_R suppress : within 6 <time_unit>
=>_R suppress : within 6 hours
```

**Unique Parse Tree:**

```text
<action_stmt>
└── <suppress_stmt>
    ├── "suppress" (TOKEN_KW_SUPPRESS)
    ├── ":" (TOKEN_COLON)
    └── <within_clause>
        ├── "within" (TOKEN_KW_WITHIN)
        └── <duration_expr>
            ├── 6 (TOKEN_INT_LIT)
            └── <time_unit> -> hours (TOKEN_IDENTIFIER)
```

#### 3.8.2 Targeted Repeat Suppression (`suppress repeat_of : Hyperkalemia_Alert within 4 hours`)

**Leftmost Derivation (`=>_L`):**

```text
     <action_stmt>
=>_L <suppress_stmt>
=>_L suppress <repeat_suppression>
=>_L suppress repeat_of : Hyperkalemia_Alert <within_clause>
=>_L suppress repeat_of : Hyperkalemia_Alert within <duration_expr>
=>_L suppress repeat_of : Hyperkalemia_Alert within 4 <time_unit>
=>_L suppress repeat_of : Hyperkalemia_Alert within 4 hours
```

**Rightmost Derivation (`=>_R`):**

```text
     <action_stmt>
=>_R <suppress_stmt>
=>_R suppress <repeat_suppression>
=>_R suppress repeat_of : Hyperkalemia_Alert <within_clause>
=>_R suppress repeat_of : Hyperkalemia_Alert within <duration_expr>
=>_R suppress repeat_of : Hyperkalemia_Alert within 4 <time_unit>
=>_R suppress repeat_of : Hyperkalemia_Alert within 4 hours
```

**Unique Parse Tree:**

```text
<action_stmt>
└── <suppress_stmt>
    ├── "suppress" (TOKEN_KW_SUPPRESS)
    └── <repeat_suppression>
        ├── "repeat_of" (TOKEN_IDENTIFIER, contextual)
        ├── ":" (TOKEN_COLON)
        ├── Hyperkalemia_Alert (TOKEN_IDENTIFIER)
        └── <within_clause>
            ├── "within" (TOKEN_KW_WITHIN)
            └── <duration_expr>
                ├── 4 (TOKEN_INT_LIT)
                └── <time_unit> -> hours (TOKEN_IDENTIFIER)
```

---

### 3.9 `for` Declaration and `when <Obj>.<member>` Event Trigger

**Target statements:**

```helix
rule ForEventDemo:
    for patient : Patient
    when Observation.created
    alert : "Created"
end rule
```

Because `alert` immediately follows `when Observation.created`, `is_event_trigger_ahead()` selects `<event_trigger>` instead of `<when_stmt>`.

#### 3.9.1 `for` Declaration (`for patient : Patient`)

**Production rules:**

```bnf
<rule_element> ::= <for_decl>
<for_decl>     ::= "for" IDENTIFIER ":" IDENTIFIER
```

**Leftmost Derivation (`=>_L`):**

```text
     <rule_element>
=>_L <for_decl>
=>_L for patient : Patient
```

**Rightmost Derivation (`=>_R`):**

```text
     <rule_element>
=>_R <for_decl>
=>_R for patient : Patient
```

**Unique Parse Tree:**

```text
<rule_element>
└── <for_decl>
    ├── "for" (TOKEN_KW_FOR)
    ├── patient (TOKEN_IDENTIFIER)
    ├── ":" (TOKEN_COLON)
    └── Patient (TOKEN_IDENTIFIER)
```

#### 3.9.2 Event Trigger (`when Observation.created`)

**Production rules:**

```bnf
<rule_element>  ::= <event_trigger>
<event_trigger> ::= "when" IDENTIFIER <dot_chain>
<dot_chain>     ::= "." <member_name>
<member_name>   ::= IDENTIFIER
```

**Leftmost Derivation (`=>_L`):**

```text
     <rule_element>
=>_L <event_trigger>
=>_L when Observation <dot_chain>
=>_L when Observation . <member_name>
=>_L when Observation . created
```

**Rightmost Derivation (`=>_R`):**

```text
     <rule_element>
=>_R <event_trigger>
=>_R when Observation <dot_chain>
=>_R when Observation . <member_name>
=>_R when Observation . created
```

**Unique Parse Tree:**

```text
<rule_element>
└── <event_trigger>
    ├── "when" (TOKEN_KW_WHEN)
    ├── Observation (TOKEN_IDENTIFIER)
    └── <dot_chain>
        ├── "." (TOKEN_DOT)
        └── <member_name> -> created (TOKEN_IDENTIFIER)
```

---

### 3.10 Metadata Declarations (`intent`, `schedule`) and All 12 Core Time Units

**Target rule covering `intent`, `schedule`, and all 12 core time units:**

```helix
rule TimeUnitsDemo:
    intent : "Verify all twelve core time units"
    schedule : 1 s
    schedule : 1 second
    schedule : 30 seconds
    schedule : 5 m
    schedule : 1 minute
    schedule : 15 minutes
    schedule : 2 h
    schedule : 1 hour
    schedule : 24 hours
    schedule : 1 d
    schedule : 1 day
    schedule : 7 days
end rule
```

#### 3.10.1 `intent` Declaration (`intent : "Verify all twelve core time units"`)

**Production rules:**

```bnf
<rule_element> ::= <intent_decl>
<intent_decl>  ::= "intent" ":" STRING_LIT
```

**Leftmost Derivation (`=>_L`):**

```text
     <rule_element>
=>_L <intent_decl>
=>_L intent : "Verify all twelve core time units"
```

**Rightmost Derivation (`=>_R`):**

```text
     <rule_element>
=>_R <intent_decl>
=>_R intent : "Verify all twelve core time units"
```

**Unique Parse Tree:**

```text
<rule_element>
└── <intent_decl>
    ├── "intent" (TOKEN_KW_INTENT)
    ├── ":" (TOKEN_COLON)
    └── "Verify all twelve core time units" (TOKEN_STRING_LIT)
```

#### 3.10.2 `schedule` Declaration and Core `<time_unit>` Derivation

All 12 core time units use the same rule chain under `<schedule_decl>`. The table below gives the exact `=>_L` and `=>_R` steps for `schedule : 15 minutes` and lists all 12 core unit expansions.

**Production rules:**

```bnf
<rule_element>  ::= <schedule_decl>
<schedule_decl> ::= "schedule" ":" <duration_expr>
<duration_expr> ::= INT_LIT <time_unit>
<time_unit>     ::= "s" | "second" | "seconds"
                  | "m" | "minute" | "minutes"
                  | "h" | "hour" | "hours"
                  | "d" | "day" | "days"
```

**Leftmost Derivation (`=>_L`):**

```text
     <rule_element>
=>_L <schedule_decl>
=>_L schedule : <duration_expr>
=>_L schedule : 15 <time_unit>
=>_L schedule : 15 minutes
```

**Rightmost Derivation (`=>_R`):**

```text
     <rule_element>
=>_R <schedule_decl>
=>_R schedule : <duration_expr>
=>_R schedule : 15 <time_unit>
=>_R schedule : 15 minutes
```

**Core `<time_unit>` final-step derivations (identical for `=>_L` and `=>_R`):**

```text
schedule : 1 <time_unit>  =>_L  schedule : 1 s        (and =>_R)
schedule : 1 <time_unit>  =>_L  schedule : 1 second   (and =>_R)
schedule : 30 <time_unit> =>_L  schedule : 30 seconds (and =>_R)
schedule : 5 <time_unit>  =>_L  schedule : 5 m        (and =>_R)
schedule : 1 <time_unit>  =>_L  schedule : 1 minute   (and =>_R)
schedule : 15 <time_unit> =>_L  schedule : 15 minutes (and =>_R)
schedule : 2 <time_unit>  =>_L  schedule : 2 h        (and =>_R)
schedule : 1 <time_unit>  =>_L  schedule : 1 hour     (and =>_R)
schedule : 24 <time_unit> =>_L  schedule : 24 hours   (and =>_R)
schedule : 1 <time_unit>  =>_L  schedule : 1 d        (and =>_R)
schedule : 1 <time_unit>  =>_L  schedule : 1 day      (and =>_R)
schedule : 7 <time_unit>  =>_L  schedule : 7 days     (and =>_R)
```

**Unique Parse Tree (showing all 12 core `<time_unit>` terminals):**

```text
<rule_element>
└── <schedule_decl>
    ├── "schedule" (TOKEN_KW_SCHEDULE)
    ├── ":" (TOKEN_COLON)
    └── <duration_expr>
        ├── 15 (TOKEN_INT_LIT)
        └── <time_unit>
            └── minutes (TOKEN_IDENTIFIER; valid core set:
                s | second | seconds | m | minute | minutes |
                h | hour | hours | d | day | days)
```

---

### 3.11 Complete `rule ... end rule` Program

**Target program:**

```helix
# Complete clinical rule program
rule Hyperkalemia_Alert:
    intent : "Detect high serum potassium"
    schedule : 15 minutes
    bind site "Hospital_B"
        source : FHIR_R4
        terminology : k -> LOINC["potassium"]
    end bind
    for patient : Patient
    when Observation.created
    let limit := 5.5
    when k.latest >= limit:
    then:
        alert level : interruptive
        suppress repeat_of : Hyperkalemia_Alert within 4 hours
    otherwise:
        alert : "Normal"
    end when
end rule
```

The lexer skips `# Complete clinical rule program` and emits `TOKEN_EOF` after `end rule`.

**Top-level production rules:**

```bnf
<program>      ::= <rule_decl> EOF
<rule_decl>    ::= "rule" IDENTIFIER ":" <rule_body> "end" "rule"
<rule_body>    ::= <rule_body> <rule_element> | <rule_element>
<rule_element> ::= <intent_decl> | <schedule_decl> | <bind_decl>
                 | <for_decl> | <event_trigger> | <let_decl> | <when_stmt>
<stmt_list>    ::= <stmt_list> <statement_in_branch> | <statement_in_branch>
```

*(Each leaf statement uses the exact sub-productions proved in Sections 3.1 through 3.10. Below, `<E1>` through `<E7>` are the seven `<rule_element>` non-terminals inside `<rule_body>`, expanded explicitly from their grammar names.)*

**Leftmost Derivation (`=>_L`):**

```text
     <program>
=>_L <rule_decl> EOF
=>_L rule Hyperkalemia_Alert : <rule_body> end rule EOF
=>_L rule Hyperkalemia_Alert : <rule_body> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : <rule_body> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : <rule_body> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : <rule_body> <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : <rule_body> <rule_element> <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : <rule_body> <rule_element> <rule_element> <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : <rule_element> <rule_element> <rule_element> <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : <intent_decl> <rule_element> <rule_element> <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" <rule_element> <rule_element> <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" <schedule_decl> <rule_element> <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : <duration_expr> <rule_element> <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 <time_unit> <rule_element> <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes <rule_element> <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes <bind_decl> <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind <site_decl> <site_items> end bind <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" <site_items> end bind <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" <site_items> <site_item> end bind <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" <site_item> <site_item> end bind <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" <source_decl> <site_item> end bind <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 <site_item> end bind <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 <terminology_decl> end bind <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind <rule_element> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind <for_decl> <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient <rule_element> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient <event_trigger> <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created <rule_element> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created <let_decl> <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 <rule_element> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 <when_stmt> end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when <comparison_expr> : then : <stmt_list> otherwise : <stmt_list> end when end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : <stmt_list> otherwise : <stmt_list> end when end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : <stmt_list> <statement_in_branch> otherwise : <stmt_list> end when end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : <statement_in_branch> <statement_in_branch> otherwise : <stmt_list> end when end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : <alert_stmt> <statement_in_branch> otherwise : <stmt_list> end when end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive <statement_in_branch> otherwise : <stmt_list> end when end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive <suppress_stmt> otherwise : <stmt_list> end when end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : <stmt_list> end when end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : <statement_in_branch> end when end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : <alert_stmt> end when end rule EOF
=>_L rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
```

**Rightmost Derivation (`=>_R`):**

```text
     <program>
=>_R <rule_decl> EOF
=>_R rule Hyperkalemia_Alert : <rule_body> end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> <rule_element> end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> <when_stmt> end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> when <comparison_expr> : then : <stmt_list> otherwise : <stmt_list> end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> when <comparison_expr> : then : <stmt_list> otherwise : <statement_in_branch> end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> when <comparison_expr> : then : <stmt_list> otherwise : <alert_stmt> end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> when <comparison_expr> : then : <stmt_list> otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> when <comparison_expr> : then : <stmt_list> <statement_in_branch> otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> when <comparison_expr> : then : <stmt_list> <suppress_stmt> otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> when <comparison_expr> : then : <stmt_list> suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> when <comparison_expr> : then : <statement_in_branch> suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> when <comparison_expr> : then : <alert_stmt> suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> when <comparison_expr> : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> <rule_element> when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> <let_decl> when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> <rule_element> let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> <event_trigger> let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> <rule_element> when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> <for_decl> when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> <rule_element> for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> <bind_decl> for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> bind <site_decl> <site_items> end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> bind <site_decl> <site_items> <site_item> end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> bind <site_decl> <site_items> <terminology_decl> end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> bind <site_decl> <site_items> terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> bind <site_decl> <site_item> terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> bind <site_decl> <source_decl> terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> bind <site_decl> source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> <rule_element> bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> <schedule_decl> bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> schedule : <duration_expr> bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> schedule : 15 <time_unit> bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_body> schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <rule_element> schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : <intent_decl> schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
=>_R rule Hyperkalemia_Alert : intent : "Detect high serum potassium" schedule : 15 minutes bind site "Hospital_B" source : FHIR_R4 terminology : k -> LOINC [ "potassium" ] end bind for patient : Patient when Observation . created let limit := 5.5 when k . latest >= limit : then : alert level : interruptive suppress repeat_of : Hyperkalemia_Alert within 4 hours otherwise : alert : "Normal" end when end rule EOF
```

**Unique Parse Tree:**

```text
<program>
├── <rule_decl>
│   ├── "rule" (TOKEN_KW_RULE)
│   ├── Hyperkalemia_Alert (TOKEN_IDENTIFIER)
│   ├── ":" (TOKEN_COLON)
│   ├── <rule_body>
│   │   ├── <rule_element> -> <intent_decl>
│   │   │   ├── "intent" (TOKEN_KW_INTENT)
│   │   │   ├── ":" (TOKEN_COLON)
│   │   │   └── "Detect high serum potassium" (TOKEN_STRING_LIT)
│   │   ├── <rule_element> -> <schedule_decl>
│   │   │   ├── "schedule" (TOKEN_KW_SCHEDULE)
│   │   │   ├── ":" (TOKEN_COLON)
│   │   │   └── <duration_expr> -> 15 (TOKEN_INT_LIT), <time_unit> -> minutes (TOKEN_IDENTIFIER)
│   │   ├── <rule_element> -> <bind_decl>
│   │   │   ├── "bind" (TOKEN_KW_BIND)
│   │   │   ├── <site_decl> -> "site" (TOKEN_KW_SITE), "Hospital_B" (TOKEN_STRING_LIT)
│   │   │   ├── <site_items>
│   │   │   │   ├── <source_decl> -> "source" (TOKEN_KW_SOURCE), ":" (TOKEN_COLON), FHIR_R4 (TOKEN_IDENTIFIER)
│   │   │   │   └── <terminology_decl>
│   │   │   │       ├── "terminology" (TOKEN_KW_TERMINOLOGY)
│   │   │   │       ├── ":" (TOKEN_COLON)
│   │   │   │       └── <terminology_mapping> -> k, "->", LOINC, "[", "potassium", "]"
│   │   │   ├── "end" (TOKEN_KW_END)
│   │   │   └── "bind" (TOKEN_KW_BIND)
│   │   ├── <rule_element> -> <for_decl>
│   │   │   ├── "for" (TOKEN_KW_FOR)
│   │   │   ├── patient (TOKEN_IDENTIFIER)
│   │   │   ├── ":" (TOKEN_COLON)
│   │   │   └── Patient (TOKEN_IDENTIFIER)
│   │   ├── <rule_element> -> <event_trigger>
│   │   │   ├── "when" (TOKEN_KW_WHEN)
│   │   │   ├── Observation (TOKEN_IDENTIFIER)
│   │   │   └── <dot_chain> -> "." (TOKEN_DOT), <member_name> -> created (TOKEN_IDENTIFIER)
│   │   ├── <rule_element> -> <let_decl>
│   │   │   ├── "let" (TOKEN_KW_LET)
│   │   │   ├── limit (TOKEN_IDENTIFIER)
│   │   │   ├── ":=" (TOKEN_ASSIGN)
│   │   │   └── <expression> -> ... -> 5.5 (TOKEN_FLOAT_LIT)
│   │   └── <rule_element> -> <when_stmt>
│   │       ├── "when" (TOKEN_KW_WHEN)
│   │       ├── <comparison_expr>
│   │       │   ├── <postfix_expr> -> k (TOKEN_IDENTIFIER), ".", <member_name> -> "latest" (TOKEN_KW_LATEST)
│   │       │   ├── <comp_op> -> ">=" (TOKEN_GTE)
│   │       │   └── <primary_expr> -> limit (TOKEN_IDENTIFIER)
│   │       ├── ":" (TOKEN_COLON)
│   │       ├── "then" (TOKEN_KW_THEN)
│   │       ├── ":" (TOKEN_COLON)
│   │       ├── <stmt_list>
│   │       │   ├── <alert_stmt> -> "alert" (TOKEN_KW_ALERT), <alert_level> -> "level", ":", interruptive
│   │       │   └── <suppress_stmt> -> "suppress" (TOKEN_KW_SUPPRESS), <repeat_suppression>
│   │       │       ├── "repeat_of" (TOKEN_IDENTIFIER, contextual)
│   │       │       ├── ":" (TOKEN_COLON)
│   │       │       ├── Hyperkalemia_Alert (TOKEN_IDENTIFIER)
│   │       │       └── <within_clause> -> "within", <duration_expr> -> 4, hours
│   │       ├── "otherwise" (TOKEN_KW_OTHERWISE)
│   │       ├── ":" (TOKEN_COLON)
│   │       ├── <stmt_list> -> <alert_stmt> -> "alert", ":", "Normal" (TOKEN_STRING_LIT)
│   │       ├── "end" (TOKEN_KW_END)
│   │       └── "when" (TOKEN_KW_WHEN)
│   ├── "end" (TOKEN_KW_END)
│   └── "rule" (TOKEN_KW_RULE)
└── EOF (TOKEN_EOF)
```

---

### 3.12 Lexical Error Rejection (`TOKEN_ERROR`)

`TOKEN_ERROR` is a terminal sentinel in `include/token.h`, but no production rule in Section 2 accepts `TOKEN_ERROR`. When the lexer scans an invalid lexeme, it emits `TOKEN_ERROR` and increments `diag->lexical_errors`. The parser then rejects `TOKEN_ERROR` at `impl_parse_primary_expr()` with `"Expected expression"` and enters panic-mode recovery (`synchronize()`).

**Invalid input examples (all rejected by `./build/native/helix --check`):**

```text
rule LexErrorDemo:
    # Lone '!' produces TOKEN_ERROR ("!")
    let a := !ready
    # Bad numeric suffix produces TOKEN_ERROR ("123abc")
    let b := 123abc
    # Multiple decimal points produce TOKEN_ERROR ("12.34.56")
    let c := 12.34.56
    # Unclosed string produces TOKEN_ERROR ("Unterminated string")
    let d := "unclosed
    # Bad escape sequence produces TOKEN_ERROR ("\"bad\\q\"")
    let e := "bad\q"
    # Invalid character '@' produces TOKEN_ERROR ("@")
    let f := @
    # Invalid character '$' produces TOKEN_ERROR ("$")
    let g := $100
end rule
```

**Failed derivation trace for `let f := @`:**

```text
     <let_decl>
=>_L let f := <expression>
=>_L let f := <or_expr> -> ... -> <primary_expr>
     FAIL: lookahead is TOKEN_ERROR ("@"); no production derives TOKEN_ERROR.
```

Because no grammar rule derives `TOKEN_ERROR`, no valid parse tree exists for any token stream that contains a lexical error.
