# LSP incremental hints and caching

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../lsp.md)
<!-- END LANGUAGE NAVIGATION -->

`lepus lsp` uses six queues for completion/signatures, hover/definitions, semantic tokens/outlines, workspace queries, macro previews, and compiler diagnostics. The protocol thread continues to receive edits and cancellations. JSON-RPC IDs pair responses with requests, and a mutex protects complete output frames. [中文](lsp.md)

The editor completes type aliases, navigates to their declarations, and shows the resolved target type on hover. Place the cursor on an alias or one of its arguments and run **Lepus: Preview Type Alias Expansion** to see the spelling and the compiler-expanded type in the Output panel. For valid code, the expansion includes default arguments and module resolution, including new unsaved modules that are open in the editor. Alias declarations show their target with symbolic parameters. When compiler analysis is incomplete, the editor may show a provisional preview from source. Enum variants qualified through an alias support completion and navigation.

Literal text in an interpolated string retains string highlighting. The expressions in `f"let {name} = {dumpNode(expr, pool)}"` receive code highlighting, and variables, functions, and qualified names link from their original identifier ranges to their definitions. Interpolation uses normal scope, module, and reference lookup. Nested and unfinished interpolations retain support for symbols already entered.

## Types, macros and safe refactoring

The compiler exports macro-generated structs and methods from its registered declaration tables for completion, hover, signatures, document outlines and source navigation. For example, `$RECORD<int64>(Box)` and `$RECORD<String>(Label)` expose concrete `value` fields and `create` methods, while `$GETTER(read,value)` exposes `Counter.read`. Unsaved documents are supported. Incomplete member expressions inside ordinary function bodies use an isolated analysis copy to verify outer declarations without changing editor text. Hygienic private names remain hidden. Generated declarations cannot be renamed directly; edit the macro arguments or template instead. Navigation selects a real name in the invocation arguments when available, otherwise the macro invocation origin.

Closures without an explicit result type infer it from their tail expression and `return` expressions. Generic closures retain type parameters and instantiate them at calls. When a closure returns another closure or a named function, hints preserve the parameters and result at every `fn` level; successive calls unwrap one level at a time. Struct members initialized with `let` closures share this inference. Integer arithmetic follows the compiler's literal range adaptation, width and unsigned rules; comparisons respect operator precedence. Ambiguous results remain unknown rather than guessing a concrete type.

Explicit higher-order closures retain their outer signature. For example, `let f = fn (int64 fn(int64) a, int64 fn(int64) b) -> (int64 fn(int64)) { a };` displays as `(int64 fn(int64)) fn(int64 fn(int64), int64 fn(int64))`. Calling `f(a, b)` retains the returned function signature; another call yields `int64`. Undefined type spellings remain as written and are reported by compiler diagnostics rather than silently corrected.

Recursive closures declare the function variable first and assign a closure referring to that binding afterwards: the declaration supplies the complete signature, the closure body resolves the name to the declared binding, and calls happen after assignment. The assignment target supplies the omitted parameter types. In the following example, `x` is `int64` both in the parameter list and the body; LSP provides hover, completion details and an inlay type hint. Calls occur after assignment:

```lepus
fn main() {
    int64 fn(int64) fac;
    fac = fn(x) { if (x >= 1) { fac(x - 1) * x } else { 1 } };
    println("fac(3)={}", fac(3));
}
```

This body computes factorial and prints `fac(3)=6`. Assignment targets respect lexical shadowing and also support function-typed struct fields. [Chapter 19](../../book/en/19-closures.md) also includes Fibonacci and call counters showing that closure bodies execute when invoked.

Completion, hover, definitions and refactoring share binding scans and type queries. Original document URIs and declaration offsets distinguish shadowed names. Queries cover `for(let item in values)` element types, generic fields and method results, inference of direct function type parameters, explicit generic arguments, nested `fn` results and contextual anonymous function parameters. Uncertain types do not produce inlay hints; compiler diagnostics remain authoritative.

`let` hover shows the complete inferred type on either the variable or the `let` keyword, including generic arguments and nested function signatures. Function types additionally describe parameters and return types. Unknown inference is reported explicitly. `textDocument/inlayHint` displays inferred types for `let` bindings and contextual parameters; VS Code users can disable `lepus.inlayHints.enabled` or use the editor's inlay hint settings.

Macro signature help reads structured headers with ordered and repeated round, square and curly groups, plus type parameters. Incomplete final groups can receive hints without relaxing compilation. Preview invokes the real compiler and displays hygienic ASTs with invocation navigation, without internal binding identifiers. Macro and higher-order closure let hints use compiler-confirmed static types.

`lepus/expandMacro` accepts `mode: "one"` or `"all"` (default), plus an optional LSP position selecting the current call. Without a position it lists calls in the current file. Both views reuse production expansion results and dependency caches, showing parameter caches, known inferred types, readable symbols, and call/definition/field origins. The plugin offers current-call one-step/full expansion, symbol highlighting, and source navigation. Generated trees are read-only and internal names are not renamed in source. The CLI option `--macro-backtrace short|full` selects diagnostic frames, defaulting to full.

References and rename use uniquely resolved declarations for local variables, parameters, fields, functions, types and cross-module source references, including unsaved buffers. Rename emits versioned `WorkspaceEdit.documentChanges`, and the client checks open document versions again before applying. Strings, comments and generated names are untouched. Reserved symbols, ambiguous overloads, collisions and unresolvable occurrences in macro templates reject the entire rename. Generic parameters, macro parameters and embedded standard library declarations without original source locations are currently excluded, as are syntax fragments without unique bindings.

Ownership diagnostics preserve compiler codes, severity and primary ranges. When an original binding is identified, related information points to its declaration and relevant explicit capture, `move` or `defer` usage. It explains the primary diagnostic and never changes `move` to `copy` automatically.

## Edits and hints

VS Code sends actual document versions and UTF-16 edit ranges. Immutable source snapshots share lexical, line, scope, and declaration indices, built once per version. Hint workers share standard library declarations. Hover and completion can return before full compiler diagnostics finish.

Diagnostics have a 250 millisecond debounce and retain the newest pending task. Saving starts a check immediately. New checks cancel old ones and terminate obsolete compiler subprocesses. Editor cancellation tokens become `$/cancelRequest` notifications. A new request of the same hint category for the same document cancels its predecessor. Stale responses and diagnostics do not replace current editor content; closing a file clears its diagnostics.

Checks use the original source path and stdin text. Unsaved documents overlay imports and includes without writing source files. Diagnostic caches validate source, dependencies, configuration, and lock file fingerprints. Dependency edits refresh their users; closing an unsaved dependency restores disk content. File watchers report `.lep`, `.inc`, `.toml`, and `.lock` additions, changes, and removals.

The compiler still performs complete type and borrow checking. Fast hints and final diagnostics can finish at different times. `fn move() { a }` takes ownership of a, so reading a afterwards still produces LEP1205. Capture keywords have contextual hover text, and LEP1205 marks the offending variable on its reported line.

## Analysis and syntax error recovery

A semantic check preprocesses up to three upcoming local imports in parallel. Recursive import traversal and semantic analysis retain source order, including cycle detection and the first diagnostic. Editor checks reuse preprocessed modules according to the build stamp, executable identity, and project options, and validate dependency contents.

If a small edit inside a function interrupts semantic analysis, the editor can preserve compiler-derived type hints from the last successful check on complete lines before the edit. The server revalidates dependencies and uses the current source for declarations affected by the change. It continues to publish syntax diagnostics for the current source.

## Cache location and cleanup

Caches live in `build/lsp/` beside the lepus executable. With the bundled compiler this is the extension's `bin/build/lsp/`; with `lepus.path` it is beside the configured compiler. The project directory does not select the cache location.

Create `compiler.toml` beside the compiler and restart the LSP to apply it. The defaults are shown below.

```toml
[lsp]
cache = true
cleanup_minutes = 15
```

`cache = false` disables disk caching and reuse of full check reports. In-memory lexical indexes and the last successful hints still support the active editing session, and independent imports still run in parallel. The cleanup interval accepts 1 to 1440 minutes and defaults to 15. Cleanup continues to handle existing files when disk caching is disabled.

| Directory | Contents |
| --- | --- |
| `index/` | Document declaration indices validated against compiler identity and source fingerprints |
| `diagnostics/` | Full compiler diagnostics and dependency fingerprints keyed by source snapshot for reuse after undo |
| `preprocess/` | Existing incremental compilation preprocessing and module caches |

Cleanup runs at startup and at the configured interval, including while the server is idle. It keeps regular cache files dated today in the machine's local time zone. Reuse of today's index and diagnostic files refreshes their timestamps at most once an hour. Above 256 MiB, oldest files are evicted toward 192 MiB. Files newer than ten minutes are protected, so active writes may temporarily exceed the quota. Cleanup stays inside `build/lsp/`, skips symlinks, and preserves other build files.

Memory indices use estimated 64 MiB and 256 entry eviction thresholds; disk source text uses 32 MiB and 512 entries. Least recently used records are evicted first. Active request snapshots remain alive until their requests finish, and one oversized file may exceed a threshold. These thresholds control caches rather than total process memory. Unwritable or damaged persistent caches fall back to analysis. Once the service exits, `build/lsp/` can be removed manually and will be regenerated. Published VSIX packages exclude runtime caches.

Binding scans have a separate limit of sixteen entries and sixteen MiB in total; individual entries above one MiB are not cached.

## Verification

Run `python tools/run_module_gates.py lsp --lepus <compiler-path>` for the LSP-only gates, covering native protocol requests, types and scopes, macros, caches and performance, plus client cancellation, providers and highlighting. Closure tests use `--lsp-only` to skip program execution; this module does not run runtime or native builds application regressions. The selected compiler is passed to all protocol tests through environment variables.

[Closure risk tests](../../../tests/lepus_lsp_risks.py) compare hover on `let` and its binding with completion details, covering shadowing, identical closure text, local inference, unknown branches and signatures after consecutive edits. An unknown branch must not be discarded in favor of a concrete type from another branch. [Highlight performance tests](../../../tests/lepus_lsp_highlight_speed.py) verify token encoding, UTF-16 positions, repeated requests and invalidation after edits for multiline and long-line documents, and report request timings.

Semantic highlighting advances lexical positions and UTF-16 columns in source order, avoiding repeated scans from the start of a long line. Chinese text, non-BMP characters and multiline comments retain protocol positions. Highlight requests perform only the required binding scan instead of scanning twice with different type sets. `alias` is a contextual keyword of `type alias` and is highlighted as a keyword only there; it remains an ordinary identifier that may name variables, parameters or functions.

[tests/lepus_lsp_performance.py](../../../tests/lepus_lsp_performance.py) covers concurrent hints/diagnostics, UTF-16 edits, unsaved dependencies and close rollback, report reuse, restart recovery, corrupted cache fallback, age cleanup, and quota cleanup. [Capture tests](../../../tests/lepus_lsp_lambda_capture.py) verify hover and diagnostic ranges. [Client tests](../../../vscode/test/lspCancellation.js) cover out of order responses and cancellation listener disposal.

[Semantic/refactoring tests](../../../tests/lepus_lsp_semantic_features.py) cover complete type hover, contextual anonymous functions, repeated macro groups, incomplete calls, integer slot origins, cross-module versioned rename, shadowing and collision rejection, related cleanup locations and a latency gate for two thousand references. [Editor provider tests](../../../vscode/test/semanticProviders.js) check actual API conversion, stale version rejection and the hint setting.

On the same Windows machine with a 600 function file, first hover took approximately 1.52 seconds in 0.17.1 and 0.16 seconds in 0.17.2. Repeated semantic token requests took about 0.70 and 0.02 seconds. These measurements describe language service requests; overall editor responsiveness also depends on project size, extensions, and machine load.

[Command line manual](README.md) · [Documentation index](../../en/README.md)

## Semantic budgets and editing

Requests use immutable document snapshots. Diagnostics, type hints and macro previews share reports validated against actual dependencies. At most two semantic compiler processes run, with waiting interactive work prioritized. Each lane queues up to 128 items or an estimated 16 MiB of snapshots; an empty queue can accept one larger item. Reports retain at most 64 entries and an estimated 32 MiB of serialized JSON, excluding entries above 8 MiB. These are not process-wide memory caps. Edits cancel old requests, and shutdown waits for reclamation.

Warning fixes use the current compiler report and version checks. Standard declarations open in read-only `lepus-stdlib:` source. Cross-file rename also verifies content fingerprints and rejects ambiguity or conflicts. Interface/match TODO edits must pass an isolated compiler check; unsupported candidates are omitted. Macro origin summaries use actual compiler locations. VSCode target/output selection makes undoable TOML edits, and build saves dirty configuration first. See the [toolchain reference](../../en/09-toolchain.md).

The native LSP provides `textDocument/foldingRange` for multiline brace blocks in functions, types and control flow. Braces inside strings and comments are ignored. Closing brace lines remain visible; unfinished blocks extend to the end of the file. VSCode also retains macro directive folding.
