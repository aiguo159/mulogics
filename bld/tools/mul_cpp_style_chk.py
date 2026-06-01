#!/usr/bin/env python3
"""
mul C++ Style Checker

Checks for violations of the mul coding conventions defined in docs/coding_conventions.md.

Usage:
    python3 mul_cpp_style_chk.py <file1.cpp> [file2.cpp ...]
    python3 mul_cpp_style_chk.py --dir <directory> [--recursive]

Exit codes:
    0: No violations found
    1: Violations found
    2: Error (e.g., file not found)
"""

import argparse
import os
import re
import sys
from typing import List, Optional, Tuple

from mul_cpp_style import (
    Severity, Violation, SOURCE_EXTENSIONS, STL_ALLOWED_NAMES,
    find_files, derive_include_guard_suffix, read_file_content,
    is_include_guard_ifndef
)


class StyleChecker:
    """Checks a single file for style violations."""

    def __init__(self, filepath: str, content: str):
        self.filepath = filepath
        self.content = content
        self.lines = content.splitlines(keepends=True)
        self.violations: List[Violation] = []

    def add_violation(self, line: int, column: int, severity: Severity,
                      rule: str, message: str):
        self.violations.append(Violation(
            file=self.filepath,
            line=line,
            column=column,
            severity=severity,
            rule=rule,
            message=message
        ))

    def check_all(self) -> List[Violation]:
        """Run all style checks."""
        self.check_tabs_for_indentation()
        self.check_line_length()
        self.check_trailing_whitespace()
        self.check_line_continuation_backslash()
        self.check_comment_spacing()
        self.check_multiline_comment_asterisk()
        self.check_include_guard_style()
        self.check_file_name()
        self.check_mixed_tabs_spaces_indentation()
        self.check_preprocessor_indentation()
        self.check_open_bracket_placement()
        self.check_naming_conventions()
        return self.violations

    def check_tabs_for_indentation(self):
        """Check that tabs are used for indentation, not spaces."""
        for i, line in enumerate(self.lines, start=1):
            # Skip empty lines
            if not line.strip():
                continue
            # Check if line starts with spaces (not tabs) for indentation
            match = re.match(r'^( +)(?!\*)', line)  # spaces at start, not followed by * (comment continuation)
            if match:
                # Allow spaces after tabs for alignment
                if not line.startswith('\t'):
                    self.add_violation(
                        i, 1, Severity.ERROR, "indent-tabs",
                        "Use tabs for indentation, not spaces"
                    )

    def check_mixed_tabs_spaces_indentation(self):
        """Check for mixed tabs and spaces in indentation."""
        for i, line in enumerate(self.lines, start=1):
            if not line.strip():
                continue
            # Get leading whitespace
            leading = re.match(r'^([\t ]*)', line)
            if leading:
                ws = leading.group(1)
                # Check for spaces before tabs (bad pattern)
                if re.search(r' \t', ws):
                    self.add_violation(
                        i, 1, Severity.ERROR, "indent-mixed",
                        "Mixed tabs and spaces in indentation (space before tab)"
                    )

    def check_line_length(self, max_length: int = 80, tab_width: int = 4):
        """Check that lines don't exceed max length when tabs are 4-space wide."""
        for i, line in enumerate(self.lines, start=1):
            # Expand tabs to calculate visual length
            expanded = line.rstrip('\n\r').expandtabs(tab_width)
            if len(expanded) > max_length:
                self.add_violation(
                    i, max_length + 1, Severity.INFO, "line-length",
                    f"Line exceeds {max_length} characters ({len(expanded)} chars with tab={tab_width})"
                )

    def check_trailing_whitespace(self):
        """Check for trailing whitespace (except line continuation)."""
        for i, line in enumerate(self.lines, start=1):
            stripped = line.rstrip('\n\r')
            # Skip lines ending with backslash (line continuation)
            if stripped.endswith('\\'):
                continue
            if stripped != stripped.rstrip():
                self.add_violation(
                    i, len(stripped.rstrip()) + 1, Severity.WARNING, "trailing-ws",
                    "Trailing whitespace"
                )

    def check_line_continuation_backslash(self):
        """Check that line continuation uses '  \\' (2 spaces before backslash)."""
        for i, line in enumerate(self.lines, start=1):
            stripped = line.rstrip('\n\r')
            if stripped.endswith('\\'):
                # Check the pattern before backslash
                # Should be "  \" (2 spaces then backslash)
                if len(stripped) >= 3:
                    before_backslash = stripped[-3:-1]
                    if before_backslash != '  ':
                        # Check if it's aligned to end of line (bad)
                        if stripped[-2] != ' ' or stripped[-3] == ' ':
                            # This is a heuristic - the rule says don't align to last position
                            # and use 2 spaces before backslash
                            if not stripped.endswith('  \\'):
                                self.add_violation(
                                    i, len(stripped) - 1, Severity.WARNING, "line-cont",
                                    "Line continuation: prefer 2 spaces before '\\'"
                                )

    def check_comment_spacing(self):
        """Check that same-line comments have 2 spaces before //."""
        for i, line in enumerate(self.lines, start=1):
            # Find // that's not at the start of line (after stripping)
            # and not inside a string
            stripped = line.lstrip()
            if stripped.startswith('//'):
                continue  # Line comment, OK

            # Simple check: find // preceded by code
            # This is a simplified check - doesn't handle strings properly
            # Match // but not /// (Doxygen)
            match = re.search(r'[^\s/](\s*)//', line)
            if match:
                # Check if this is /// (Doxygen) - skip it
                pos = match.end()
                if pos < len(line) and line[pos] == '/':
                    continue  # This is ///, skip
                spaces = match.group(1)
                if len(spaces) < 2:
                    self.add_violation(
                        i, match.start() + 1, Severity.WARNING, "comment-spacing",
                        "Use 2 spaces before same-line comments (//)"
                    )

    def check_multiline_comment_asterisk(self):
        """Check that multi-line comments don't prefix lines with '*'.

        Only check when '*' appears at column 1 or 2 (after optional single space/tab),
        which is the common multi-line comment style we want to discourage.
        """
        in_multiline = False
        for i, line in enumerate(self.lines, start=1):
            if '/*' in line and '*/' not in line:
                in_multiline = True
                continue
            if '*/' in line:
                in_multiline = False
                continue

            if in_multiline:
                # Only flag if '*' is at column 1 or 2 (common comment prefix style)
                # e.g., "* comment" or " * comment" - but not "    *this" (code)
                if re.match(r'^[ \t]?\*(?![/\w])', line):
                    self.add_violation(
                        i, 1, Severity.WARNING, "comment-asterisk",
                        "Don't prefix lines with '*' in multi-line comments"
                    )

    def check_include_guard_style(self):
        """Check include guard naming convention.

        Convention: FULL_PATH_FILE_NAME_ in all upper case
        e.g., MUL_BASE_DEFS_H_ for mul/base/defs.h
        """
        if not (self.filepath.endswith('.h') or self.filepath.endswith('.hpp')):
            return

        # Look for #ifndef pattern
        for i, line in enumerate(self.lines, start=1):
            match = re.match(r'^\s*#\s*ifndef\s+(\w+)', line)
            if match:
                guard_name = match.group(1)
                # Check if next line is #define with same name
                if i < len(self.lines):
                    next_line = self.lines[i]
                    define_match = re.match(r'^\s*#\s*define\s+(\w+)', next_line)
                    if define_match and define_match.group(1) == guard_name:
                        # This is an include guard - check naming
                        # Should be FULL_PATH_FILE_NAME_ in uppercase
                        # e.g., MUL_BASE_DEFS_H_ for mul/base/defs.h

                        # Check for leading underscore(s) - reserved for implementation
                        if guard_name.startswith('__'):
                            self.add_violation(
                                i, match.start(1) + 1, Severity.ERROR, "include-guard",
                                f"Include guard '{guard_name}' should not start with '__' (reserved)"
                            )
                        elif guard_name.startswith('_'):
                            self.add_violation(
                                i, match.start(1) + 1, Severity.ERROR, "include-guard",
                                f"Include guard '{guard_name}' should not start with '_' (reserved)"
                            )

                        if not guard_name.isupper():
                            self.add_violation(
                                i, match.start(1) + 1, Severity.ERROR, "include-guard",
                                f"Include guard '{guard_name}' should be in UPPER_CASE"
                            )
                        if not guard_name.endswith('_'):
                            self.add_violation(
                                i, match.start(1) + 1, Severity.ERROR, "include-guard",
                                f"Include guard '{guard_name}' should end with '_'"
                            )

                        # Check path match - derive expected guard from file path
                        # Match from the end of the path
                        expected_suffix = derive_include_guard_suffix(self.filepath)
                        if expected_suffix and not guard_name.endswith(expected_suffix):
                            self.add_violation(
                                i, match.start(1) + 1, Severity.ERROR, "include-guard-name",
                                f"Include guard '{guard_name}' should end with '{expected_suffix}' (from path)"
                            )
                break  # Only check first #ifndef

    def check_file_name(self):
        """Check that file name doesn't contain '-' (should use '_')."""
        basename = os.path.basename(self.filepath)
        if '-' in basename:
            self.add_violation(
                1, 1, Severity.INFO, "file-name",
                f"File name '{basename}' should use '_' instead of '-'"
            )

    def check_preprocessor_indentation(self):
        """Check that #if/#ifdef/#else/#endif blocks use one-tab indentation.

        Exception: include guard #ifndef should not introduce indentation -
        code inside the include guard is at depth 0.
        """
        # Track preprocessor nesting level
        pp_depth = 0
        in_include_guard = False
        include_guard_found = False  # Only detect include guard once per file

        for i, line in enumerate(self.lines, start=1):
            stripped = line.strip()

            # Skip non-preprocessor lines
            if not stripped.startswith('#'):
                continue

            # Parse the preprocessor directive
            pp_match = re.match(r'^#\s*(\w+)', stripped)
            if not pp_match:
                continue
            directive = pp_match.group(1)

            # Check for include guard (first #ifndef at file scope, only once)
            if directive == 'ifndef' and pp_depth == 0 and not include_guard_found:
                if self.filepath.endswith(('.h', '.hpp')):
                    # Check if next line is matching #define
                    guard_match = re.match(r'^#\s*ifndef\s+(\w+)', stripped)
                    if guard_match and i < len(self.lines):
                        next_line = self.lines[i].strip()
                        define_match = re.match(r'^#\s*define\s+(\w+)', next_line)
                        if define_match and define_match.group(1) == guard_match.group(1):
                            in_include_guard = True
                            include_guard_found = True  # Don't check again
                            # Do NOT increment pp_depth for include guard
                            continue

            # Directives that increase depth (check BEFORE incrementing)
            if directive in ('if', 'ifdef', 'ifndef'):
                # Check indentation - should have pp_depth tabs BEFORE the #
                # Convention: \t#define, not #\tdefine
                leading_match = re.match(r'^(\t*)#', line)
                if leading_match:
                    actual_tabs = len(leading_match.group(1))
                    # For nested preprocessor, check if indentation matches depth
                    if pp_depth > 0:
                        if actual_tabs < pp_depth:
                            self.add_violation(
                                i, 1, Severity.INFO, "pp-indent",
                                f"Preprocessor directive should be indented ({pp_depth} tab(s) before #)"
                            )
                pp_depth += 1

            elif directive in ('else', 'elif'):
                # These should be at current depth - 1
                pass  # Complex to check, skip for now

            elif directive == 'endif':
                # Check if this is closing the include guard (last #endif at depth 0)
                if in_include_guard and pp_depth == 0:
                    in_include_guard = False
                    # Don't decrement - include guard didn't add to depth
                else:
                    pp_depth = max(0, pp_depth - 1)

    def check_open_bracket_placement(self):
        """Check open bracket '{' placement for function definitions.

        Rules:
        - Inline functions: '{' on same line
        - Non-inline functions: '{' on next line
        - Long inline functions or multi-line args: '{' on next line
        """
        # This is a simplified check - full parsing would require understanding
        # the AST. We use heuristics instead.

        i = 0
        while i < len(self.lines):
            line = self.lines[i]
            stripped = line.strip()
            i += 1

            # Skip empty lines, comments, preprocessor
            if not stripped or stripped.startswith('//') or stripped.startswith('#'):
                continue
            if stripped.startswith('/*'):
                # Skip multi-line comment
                while i < len(self.lines) and '*/' not in self.lines[i-1]:
                    i += 1
                continue

            # Look for function definition patterns
            # Heuristic: line with ) followed by { or line ending with )
            # followed by line with just {

            # Check for "inline" keyword
            is_inline = 'inline' in line or '__inline' in line

            # Pattern: function ending with ) { on same line (for inline)
            if re.search(r'\)\s*\{', stripped):
                if not is_inline:
                    # Check if this looks like a function definition (not control flow)
                    if not re.match(r'^\s*(if|else|for|while|switch|catch|do)\b', stripped):
                        # Could be non-inline function with { on same line
                        # This is only wrong if it's truly a non-inline function
                        # Hard to detect without full parsing, so we make it INFO level
                        pass  # Skip - too many false positives

            # Pattern: line ending with ) and next line is just {
            if stripped.endswith(')') and i < len(self.lines):
                next_stripped = self.lines[i].strip() if i < len(self.lines) else ''
                if next_stripped == '{':
                    if is_inline:
                        # Check if args span multiple lines or function is short
                        # For now, just note this - may be intentional for long functions
                        pass  # Skip - may be intentional

    def check_naming_conventions(self):
        """Check naming conventions for various identifiers.

        Implemented checks:
        - Classes: PascalCase
        - Namespaces: all lowercase
        - Concepts: PascalCase with _c suffix
        - C typedef structs: snake_case with _t suffix
        - C enums: en prefix with _t suffix
        - Globals: g_, _g_, or s_ prefix

        Not implemented (requires complex parsing):
        - Functions: snake_case
        - Variables: camelCase
        - Class members: trailing _
        """
        # Track context
        in_class = False
        in_struct = False
        in_namespace = False
        brace_depth = 0

        for i, line in enumerate(self.lines, start=1):
            stripped = line.strip()

            # Track brace depth
            brace_depth += line.count('{') - line.count('}')

            # Check namespace naming (all lowercase)
            ns_match = re.match(r'^\s*namespace\s+(\w+)', line)
            if ns_match:
                ns_name = ns_match.group(1)
                if ns_name != ns_name.lower():
                    self.add_violation(
                        i, ns_match.start(1) + 1, Severity.WARNING, "naming-namespace",
                        f"Namespace '{ns_name}' should be all lowercase"
                    )

            # Check class naming (PascalCase)
            class_match = re.match(r'^\s*(?:template\s*<[^>]*>\s*)?class\s+(\w+)', line)
            if class_match:
                class_name = class_match.group(1)
                # STL-compatible iterator names are allowed (snake_case per C++ convention)
                # PascalCase: starts with uppercase, no underscores (except at end for templates)
                if not class_name[0].isupper() and class_name not in STL_ALLOWED_NAMES:
                    self.add_violation(
                        i, class_match.start(1) + 1, Severity.WARNING, "naming-class",
                        f"Class '{class_name}' should use PascalCase (start with uppercase)"
                    )

            # Check struct naming in C style (with typedef)
            # typedef struct { ... } name_t;
            typedef_struct_match = re.match(r'^\s*typedef\s+struct\s*(?:_?\w*)?\s*\{', line)
            if typedef_struct_match:
                in_struct = True

            # Check for typedef ending: } name_t;
            if in_struct:
                end_match = re.search(r'\}\s*(\w+)\s*;', line)
                if end_match:
                    type_name = end_match.group(1)
                    if not type_name.endswith('_t'):
                        self.add_violation(
                            i, end_match.start(1) + 1, Severity.WARNING, "naming-typedef",
                            f"Typedef struct '{type_name}' should have '_t' suffix"
                        )
                    in_struct = False

            # Check C++ concept naming (PascalCase with _c suffix)
            concept_match = re.match(r'^\s*(?:template\s*<[^>]*>\s*)?concept\s+(\w+)', line)
            if concept_match:
                concept_name = concept_match.group(1)
                if not concept_name.endswith('_c'):
                    self.add_violation(
                        i, concept_match.start(1) + 1, Severity.INFO, "naming-concept",
                        f"Concept '{concept_name}' should have '_c' suffix"
                    )

            # Check enum naming
            # C: typedef enum { } enName_t;
            # C++: enum Name { };
            enum_match = re.match(r'^\s*(?:typedef\s+)?enum\s*(?:class\s+)?(\w+)?', line)
            if enum_match and enum_match.group(1):
                enum_name = enum_match.group(1)
                is_c_style = 'typedef' in line

                if is_c_style:
                    # Should start with 'en' and end with '_t'
                    if not enum_name.startswith('en'):
                        self.add_violation(
                            i, enum_match.start(1) + 1, Severity.INFO, "naming-enum",
                            f"C-style enum '{enum_name}' should have 'en' prefix"
                        )
                    if not enum_name.endswith('_t'):
                        self.add_violation(
                            i, enum_match.start(1) + 1, Severity.INFO, "naming-enum",
                            f"C-style enum '{enum_name}' should have '_t' suffix"
                        )

            # Check global variable naming
            # static globals: s_ prefix
            # true globals: g_ or _g_ prefix
            global_match = re.match(r'^(static\s+)?(?:const\s+)?(?:inline\s+)?(?:GLOBAL_VAR\s+)?(\w+(?:\s*[*&])?)\s+(\w+)\s*[=;]', line)
            if global_match and brace_depth == 0:
                is_static = global_match.group(1) is not None
                var_name = global_match.group(3)
                has_global_var = 'GLOBAL_VAR' in line

                # Skip if it looks like a function declaration
                if '(' in line:
                    continue

                if is_static:
                    if not var_name.startswith('s_') and not var_name.startswith('_'):
                        # Only warn for non-const (const is often OK without prefix)
                        if 'const' not in line:
                            self.add_violation(
                                i, global_match.start(3) + 1, Severity.INFO, "naming-global",
                                f"Static global '{var_name}' should have 's_' prefix"
                            )
                elif has_global_var:
                    if not (var_name.startswith('g_') or var_name.startswith('_g_')):
                        self.add_violation(
                            i, global_match.start(3) + 1, Severity.INFO, "naming-global",
                            f"Global variable '{var_name}' should have 'g_' or '_g_' prefix"
                        )


def check_file(filepath: str) -> List[Violation]:
    """Check a single file for style violations."""
    content, error = read_file_content(filepath)
    if error:
        return [Violation(filepath, 0, 0, Severity.ERROR, "io-error", error)]

    checker = StyleChecker(filepath, content)
    return checker.check_all()


def main():
    parser = argparse.ArgumentParser(
        description='mul C++ Style Checker - checks for coding convention violations',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=__doc__
    )
    parser.add_argument('files', nargs='*', help='Files to check')
    parser.add_argument('--dir', '-d', help='Directory to check')
    parser.add_argument('--recursive', '-r', action='store_true',
                        help='Recursively check directories')
    parser.add_argument('--severity', '-s', choices=['error', 'warning', 'info'],
                        default='info', help='Minimum severity to report (default: info)')
    parser.add_argument('--quiet', '-q', action='store_true',
                        help='Only print summary')
    parser.add_argument('--stats', action='store_true',
                        help='Print statistics by rule')

    args = parser.parse_args()

    # Collect files to check
    files_to_check = list(args.files) if args.files else []
    if args.dir:
        files_to_check.extend(find_files(args.dir, args.recursive))

    if not files_to_check:
        parser.print_help()
        return 2

    # Set minimum severity
    min_severity = {
        'error': [Severity.ERROR],
        'warning': [Severity.ERROR, Severity.WARNING],
        'info': [Severity.ERROR, Severity.WARNING, Severity.INFO]
    }[args.severity]

    # Check all files
    all_violations: List[Violation] = []
    for filepath in files_to_check:
        violations = check_file(filepath)
        all_violations.extend(v for v in violations if v.severity in min_severity)

    # Print violations
    if not args.quiet:
        for v in all_violations:
            print(v)

    # Print statistics if requested
    if args.stats:
        from collections import Counter
        rule_counts = Counter(v.rule for v in all_violations)
        severity_counts = Counter(v.severity.value for v in all_violations)

        print("\n--- Statistics ---")
        print(f"Files checked: {len(files_to_check)}")
        print(f"Total violations: {len(all_violations)}")
        print("\nBy severity:")
        for sev, count in sorted(severity_counts.items()):
            print(f"  {sev}: {count}")
        print("\nBy rule:")
        for rule, count in sorted(rule_counts.items(), key=lambda x: -x[1]):
            print(f"  {rule}: {count}")

    # Print summary
    error_count = sum(1 for v in all_violations if v.severity == Severity.ERROR)
    warning_count = sum(1 for v in all_violations if v.severity == Severity.WARNING)
    info_count = sum(1 for v in all_violations if v.severity == Severity.INFO)

    print(f"\nChecked {len(files_to_check)} file(s): "
          f"{error_count} error(s), {warning_count} warning(s), {info_count} info")

    # Exit code
    if error_count > 0:
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
