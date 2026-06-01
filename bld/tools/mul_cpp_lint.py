#!/usr/bin/env python3
"""
mul C++ Style Linter (Auto-Corrector)

Auto-corrects violations of the mul coding conventions defined in docs/coding_conventions.md.

Usage:
    python3 mul_cpp_lint.py <file.cpp>              # Output to stdout
    python3 mul_cpp_lint.py -i <file1.cpp> ...      # Edit files in-place
    python3 mul_cpp_lint.py -i --dir <directory> [--recursive]

By default, outputs corrected content to stdout (like clang-format).
Use -i to edit files in-place.

Corrects ERROR and WARNING severity violations that don't involve
renaming code identifiers (struct/class names, function names, variable names).

Optional corrections (enabled via command line):
    --fun-name   Correct function naming conventions
    --var-name   Correct variable naming conventions
    --cls-name   Correct struct/class naming conventions
    --line-len   Attempt to fix long lines (experimental)
    --bracket    Correct open bracket placement
    --pp-indent  Correct preprocessor directive indentation

Exit codes:
    0: No changes needed
    1: Changes were made (or would be made)
    2: Error (e.g., file not found)
"""

import argparse
import os
import re
import sys
from dataclasses import dataclass
from typing import List, Optional, Tuple

from mul_cpp_style import (
    Severity, Violation, SOURCE_EXTENSIONS, STL_ALLOWED_NAMES,
    find_files, derive_include_guard_suffix, read_file_content,
    is_include_guard_ifndef
)


@dataclass
class Change:
    """Represents a single change made to a file."""
    line: int
    rule: str
    description: str
    old_text: str
    new_text: str

    def __str__(self):
        return f"  Line {self.line}: [{self.rule}] {self.description}"


class StyleLinter:
    """Auto-corrects style violations in a single file."""

    def __init__(self, filepath: str, content: str, options: argparse.Namespace):
        self.filepath = filepath
        self.original_content = content
        self.lines = content.splitlines(keepends=True)
        self.options = options
        self.changes: List[Change] = []

    def lint_all(self) -> Tuple[str, List[Change]]:
        """Run all auto-corrections and return (new_content, changes)."""
        # Default corrections (ERROR/WARNING, no code identifier changes)
        self.fix_trailing_whitespace()
        self.fix_tabs_for_indentation()
        self.fix_mixed_tabs_spaces()
        self.fix_comment_spacing()
        self.fix_comment_asterisk()
        self.fix_line_continuation()
        self.fix_include_guard()

        # Optional corrections (enabled via command line)
        if self.options.pp_indent:
            self.fix_preprocessor_indentation()

        if self.options.bracket:
            self.fix_open_bracket_placement()

        if self.options.cls_name:
            self.fix_class_naming()

        if self.options.fun_name:
            self.fix_function_naming()

        if self.options.var_name:
            self.fix_variable_naming()

        if self.options.line_len:
            self.fix_line_length()

        new_content = ''.join(self.lines)
        return new_content, self.changes

    def add_change(self, line: int, rule: str, description: str,
                   old_text: str, new_text: str):
        """Record a change."""
        self.changes.append(Change(line, rule, description, old_text, new_text))

    # =========================================================================
    # Default corrections (ERROR/WARNING severity, no identifier renaming)
    # =========================================================================

    def fix_trailing_whitespace(self):
        """Remove trailing whitespace (except line continuation)."""
        for i, line in enumerate(self.lines):
            stripped = line.rstrip('\n\r')
            # Skip lines ending with backslash (line continuation)
            if stripped.endswith('\\'):
                continue

            new_stripped = stripped.rstrip()
            if new_stripped != stripped:
                # Preserve line ending
                ending = line[len(stripped):]
                new_line = new_stripped + ending
                self.add_change(
                    i + 1, "trailing-ws",
                    f"Removed trailing whitespace",
                    repr(line.rstrip('\n\r')),
                    repr(new_line.rstrip('\n\r'))
                )
                self.lines[i] = new_line

    def fix_tabs_for_indentation(self):
        """Convert leading spaces to tabs for indentation."""
        for i, line in enumerate(self.lines):
            if not line.strip():
                continue

            # Match leading spaces (not part of * comment continuation)
            match = re.match(r'^( +)(?!\*)', line)
            if match and not line.startswith('\t'):
                spaces = match.group(1)
                # Convert 4 spaces to 1 tab (common convention)
                num_tabs = len(spaces) // 4
                remainder = len(spaces) % 4
                new_indent = '\t' * num_tabs + ' ' * remainder
                new_line = new_indent + line[len(spaces):]

                if new_line != line:
                    self.add_change(
                        i + 1, "indent-tabs",
                        f"Converted {len(spaces)} spaces to {num_tabs} tab(s)",
                        repr(line[:20]) + "...",
                        repr(new_line[:20]) + "..."
                    )
                    self.lines[i] = new_line

    def fix_mixed_tabs_spaces(self):
        """Fix mixed tabs and spaces in indentation (space before tab)."""
        for i, line in enumerate(self.lines):
            if not line.strip():
                continue

            # Get leading whitespace
            match = re.match(r'^([\t ]*)', line)
            if match:
                ws = match.group(1)
                # Check for spaces before tabs (bad pattern)
                if re.search(r' \t', ws):
                    # Fix by moving all tabs to the front
                    tabs = ws.count('\t')
                    spaces = ws.count(' ')
                    new_ws = '\t' * tabs + ' ' * spaces
                    new_line = new_ws + line[len(ws):]

                    self.add_change(
                        i + 1, "indent-mixed",
                        "Fixed mixed tabs/spaces (moved tabs to front)",
                        repr(ws),
                        repr(new_ws)
                    )
                    self.lines[i] = new_line

    def fix_comment_spacing(self):
        """Ensure 2 spaces before same-line // comments."""
        for i, line in enumerate(self.lines):
            stripped = line.lstrip()
            if stripped.startswith('//'):
                continue  # Line comment, skip

            # Find // preceded by code (not /// Doxygen)
            match = re.search(r'([^\s/])(\s*)(//)', line)
            if match:
                # Check if this is /// (Doxygen) - skip it
                pos = match.end()
                if pos < len(line) and line[pos] == '/':
                    continue

                spaces = match.group(2)
                if len(spaces) < 2:
                    # Replace with 2 spaces
                    before = line[:match.end(1)]
                    after = line[match.start(3):]  # Start of //
                    new_line = before + '  ' + after

                    self.add_change(
                        i + 1, "comment-spacing",
                        f"Added spacing before // comment ({len(spaces)} -> 2 spaces)",
                        line.rstrip('\n\r'),
                        new_line.rstrip('\n\r')
                    )
                    self.lines[i] = new_line

    def fix_comment_asterisk(self):
        """Remove leading '*' from multi-line comment lines.

        Only fixes when '*' appears at column 1 or 2 (common comment prefix style).
        Removes " * " (space-asterisk-space) as a unit, or "* " at column 1.
        Examples:
          " * This is a comment"   -> "This is a comment"
          " *   This is a comment" -> "  This is a comment"
          "* comment"              -> "comment"
          " *	Tab after"          -> "	Tab after"
        """
        in_multiline = False
        for i, line in enumerate(self.lines):
            if '/*' in line and '*/' not in line:
                in_multiline = True
                continue
            if '*/' in line:
                in_multiline = False
                continue

            if in_multiline:
                # Pattern 1: " * " at start (space-asterisk-space) - remove all three
                # Pattern 2: "* " at column 1 (asterisk-space) - remove both
                # Pattern 3: " *" followed by non-space - remove space and asterisk
                # Pattern 4: "*" at column 1 followed by non-space - remove just asterisk

                # Match: optional leading space, asterisk, not followed by /
                match = re.match(r'^( ?)\*(?!/)( ?)(.*)$', line)
                if match:
                    leading_space = match.group(1)  # '' or ' '
                    trailing_space = match.group(2)  # '' or ' '
                    rest = match.group(3)

                    # Remove the leading space, asterisk, and one trailing space
                    new_line = rest

                    # Preserve line ending
                    if line.endswith('\r\n'):
                        new_line = new_line.rstrip('\r\n') + '\r\n'
                    elif line.endswith('\n'):
                        new_line = new_line.rstrip('\n') + '\n'

                    self.add_change(
                        i + 1, "comment-asterisk",
                        "Removed '*' prefix from comment line",
                        line.rstrip('\n\r'),
                        new_line.rstrip('\n\r')
                    )
                    self.lines[i] = new_line

    def fix_line_continuation(self):
        """Ensure 2 spaces before line continuation backslash."""
        for i, line in enumerate(self.lines):
            stripped = line.rstrip('\n\r')
            if not stripped.endswith('\\'):
                continue

            # Check if it already ends with "  \"
            if stripped.endswith('  \\'):
                continue

            # Find the position of content before backslash
            content = stripped[:-1].rstrip()
            ending = line[len(stripped):]  # Preserve \n or \r\n
            new_line = content + '  \\' + ending

            self.add_change(
                i + 1, "line-cont",
                "Ensured 2 spaces before line continuation",
                stripped,
                new_line.rstrip('\n\r')
            )
            self.lines[i] = new_line

    def fix_include_guard(self):
        """Fix include guard naming issues."""
        if not (self.filepath.endswith('.h') or self.filepath.endswith('.hpp')):
            return

        # Find include guard
        for i, line in enumerate(self.lines):
            if i + 1 >= len(self.lines):
                break

            is_guard, guard_name = is_include_guard_ifndef(line, self.lines[i + 1])
            if not is_guard:
                continue

            # Derive expected guard name
            expected = derive_include_guard_suffix(self.filepath)

            # Check if needs fixing
            needs_fix = False
            new_guard = guard_name

            # Remove leading underscores
            if guard_name.startswith('__'):
                new_guard = guard_name[2:]
                needs_fix = True
            elif guard_name.startswith('_'):
                new_guard = guard_name[1:]
                needs_fix = True

            # Ensure uppercase
            if not new_guard.isupper():
                new_guard = new_guard.upper()
                needs_fix = True

            # Ensure trailing underscore
            if not new_guard.endswith('_'):
                new_guard = new_guard + '_'
                needs_fix = True

            # Check path match - if doesn't match expected, use expected
            if not new_guard.endswith(expected):
                new_guard = expected
                needs_fix = True

            if needs_fix and new_guard != guard_name:
                # Update #ifndef line
                new_ifndef = re.sub(
                    r'(#\s*ifndef\s+)\w+',
                    r'\g<1>' + new_guard,
                    self.lines[i]
                )
                # Update #define line
                new_define = re.sub(
                    r'(#\s*define\s+)\w+',
                    r'\g<1>' + new_guard,
                    self.lines[i + 1]
                )

                self.add_change(
                    i + 1, "include-guard",
                    f"Fixed include guard: {guard_name} -> {new_guard}",
                    guard_name,
                    new_guard
                )
                self.lines[i] = new_ifndef
                self.lines[i + 1] = new_define

            break  # Only process first include guard

    # =========================================================================
    # Optional corrections (enabled via command line)
    # =========================================================================

    def fix_preprocessor_indentation(self):
        """Fix preprocessor directive indentation within #if blocks."""
        pp_depth = 0
        in_include_guard = False
        include_guard_found = False

        for i, line in enumerate(self.lines):
            stripped = line.strip()
            if not stripped.startswith('#'):
                continue

            pp_match = re.match(r'^#\s*(\w+)', stripped)
            if not pp_match:
                continue
            directive = pp_match.group(1)

            # Check for include guard (first #ifndef at file scope)
            if directive == 'ifndef' and pp_depth == 0 and not include_guard_found:
                if self.filepath.endswith(('.h', '.hpp')):
                    if i + 1 < len(self.lines):
                        is_guard, _ = is_include_guard_ifndef(line, self.lines[i + 1])
                        if is_guard:
                            in_include_guard = True
                            include_guard_found = True
                            continue

            # Directives that increase depth
            if directive in ('if', 'ifdef', 'ifndef'):
                # Check/fix indentation before incrementing depth
                leading_match = re.match(r'^(\t*)#', line)
                if leading_match:
                    actual_tabs = len(leading_match.group(1))
                    if pp_depth > 0 and actual_tabs < pp_depth:
                        # Fix indentation
                        new_line = '\t' * pp_depth + line.lstrip()
                        self.add_change(
                            i + 1, "pp-indent",
                            f"Added {pp_depth} tab(s) before #",
                            line.rstrip('\n\r'),
                            new_line.rstrip('\n\r')
                        )
                        self.lines[i] = new_line
                pp_depth += 1

            elif directive in ('else', 'elif'):
                # Should be at depth - 1
                expected_tabs = max(0, pp_depth - 1)
                leading_match = re.match(r'^(\t*)#', line)
                if leading_match:
                    actual_tabs = len(leading_match.group(1))
                    if actual_tabs < expected_tabs:
                        new_line = '\t' * expected_tabs + line.lstrip()
                        self.add_change(
                            i + 1, "pp-indent",
                            f"Added {expected_tabs} tab(s) before #",
                            line.rstrip('\n\r'),
                            new_line.rstrip('\n\r')
                        )
                        self.lines[i] = new_line

            elif directive == 'endif':
                if in_include_guard and pp_depth == 0:
                    in_include_guard = False
                else:
                    pp_depth = max(0, pp_depth - 1)

            elif directive == 'define':
                # #define inside #if should be indented
                leading_match = re.match(r'^(\t*)#', line)
                if leading_match:
                    actual_tabs = len(leading_match.group(1))
                    if pp_depth > 0 and actual_tabs < pp_depth:
                        new_line = '\t' * pp_depth + line.lstrip()
                        self.add_change(
                            i + 1, "pp-indent",
                            f"Added {pp_depth} tab(s) before #define",
                            line.rstrip('\n\r'),
                            new_line.rstrip('\n\r')
                        )
                        self.lines[i] = new_line

    def fix_open_bracket_placement(self):
        """Fix open bracket placement for function definitions.

        Rules:
        - In-class inline functions: { on same line as )
        - Out-of-class functions (or in .cpp files): { on new line after )

        This uses heuristics since we don't have a full parser.
        """
        # Track class/struct nesting depth
        brace_depth = 0
        class_brace_depths = []  # Stack of depths where class/struct bodies start

        i = 0
        while i < len(self.lines):
            line = self.lines[i]
            stripped = line.strip()

            # Skip empty lines, comments, preprocessor
            if not stripped or stripped.startswith('//') or stripped.startswith('#'):
                i += 1
                continue

            # Track class/struct definitions
            # Match: class Foo {, struct Bar : Base {, etc.
            class_match = re.match(
                r'^(class|struct)\s+\w+.*\{\s*$', stripped
            )
            if class_match:
                # Count braces up to this point to find where class body starts
                brace_depth += 1
                class_brace_depths.append(brace_depth)
                i += 1
                continue

            # Also handle class declaration spanning multiple lines ending with {
            if stripped == '{' and i > 0:
                prev_stripped = self.lines[i - 1].strip()
                if re.match(r'^(class|struct)\s+\w+', prev_stripped):
                    brace_depth += 1
                    class_brace_depths.append(brace_depth)
                    i += 1
                    continue

            # Track brace depth
            open_braces = stripped.count('{')
            close_braces = stripped.count('}')

            # Check if we're exiting a class body
            if close_braces > 0 and class_brace_depths:
                new_depth = brace_depth + open_braces - close_braces
                while class_brace_depths and class_brace_depths[-1] > new_depth:
                    class_brace_depths.pop()

            brace_depth += open_braces - close_braces

            # Now check for function definitions
            # Heuristic: line ends with ) and next line is { OR line ends with ) {
            in_class = len(class_brace_depths) > 0

            # Pattern 1: Function ending with ){ on same line
            # e.g., "void foo() {"
            func_same_line = re.match(
                r'^.*\)\s*\{(\s*})?(\s*//.*)?$', stripped
            )

            # Pattern 2: Function ending with ) and { on next line
            # e.g., "void foo()
            #        {"
            func_split = (
                re.match(r'^.*\)\s*(const|override|noexcept|final|\[\[.*\]\])*\s*$', stripped) and
                i + 1 < len(self.lines) and
                self.lines[i + 1].strip() == '{'
            )

            if func_same_line and not in_class:
                # Out-of-class function with { on same line -> move { to new line
                # But skip if it's a one-liner like "void foo() { return x; }"
                if re.match(r'^.*\)\s*\{\s*\}\s*$', stripped):
                    # Empty body on same line - leave it
                    i += 1
                    continue
                if re.match(r'^.*\)\s*\{[^}]+\}\s*$', stripped):
                    # One-liner with body - leave it (might be intentional)
                    i += 1
                    continue

                # Move { to new line
                # Find the position of {
                brace_pos = stripped.rfind('{')
                if brace_pos > 0:
                    before_brace = stripped[:brace_pos].rstrip()
                    after_brace = stripped[brace_pos:]

                    # Get indentation of current line
                    indent_match = re.match(r'^(\s*)', line)
                    indent = indent_match.group(1) if indent_match else ''

                    # Create new lines
                    ending = '\n' if line.endswith('\n') else ''
                    new_line1 = indent + before_brace + ending
                    new_line2 = indent + after_brace + ending

                    self.add_change(
                        i + 1, "bracket",
                        "Moved '{' to new line (out-of-class function)",
                        stripped,
                        before_brace
                    )
                    self.lines[i] = new_line1
                    self.lines.insert(i + 1, new_line2)
                    i += 2
                    continue

            elif func_split and in_class:
                # In-class function with { on next line -> move { to same line
                current_line = line.rstrip('\n\r')
                next_line = self.lines[i + 1]
                next_stripped = next_line.strip()

                # Combine: add { to end of current line
                ending = '\n' if line.endswith('\n') else ''
                new_line = current_line + ' {' + ending

                self.add_change(
                    i + 1, "bracket",
                    "Moved '{' to same line (in-class function)",
                    current_line,
                    new_line.rstrip('\n\r')
                )
                self.lines[i] = new_line
                # Remove the next line that just had {
                del self.lines[i + 1]
                # Don't increment i, we deleted a line

            i += 1

    def fix_class_naming(self):
        """Fix class/struct naming to PascalCase.

        This would require updating all references - complex refactoring.
        """
        # Placeholder - would need symbol table and reference tracking
        pass

    def fix_function_naming(self):
        """Fix function naming to snake_case.

        This would require updating all call sites - complex refactoring.
        """
        # Placeholder - would need symbol table and reference tracking
        pass

    def fix_variable_naming(self):
        """Fix variable naming conventions.

        This would require updating all references - complex refactoring.
        """
        # Placeholder - would need symbol table and reference tracking
        pass

    def fix_line_length(self):
        """Attempt to fix lines exceeding 80 characters.

        This is experimental and may not always produce good results.
        """
        max_length = 80
        tab_width = 4

        for i, line in enumerate(self.lines):
            expanded = line.rstrip('\n\r').expandtabs(tab_width)
            if len(expanded) <= max_length:
                continue

            # Try simple fixes:
            # 1. If line has trailing comment, try moving it to previous line
            # 2. If line has long string, can't easily fix
            # 3. If function call with many args, can't easily fix

            # For now, just skip - this needs human intervention
            pass


def lint_file(filepath: str, options: argparse.Namespace) -> Tuple[str, List[Change], str]:
    """Lint a single file.

    Returns (new_content, changes, error_message).
    """
    content, error = read_file_content(filepath)
    if error:
        return "", [], error

    linter = StyleLinter(filepath, content, options)
    new_content, changes = linter.lint_all()
    return new_content, changes, ""


def main():
    parser = argparse.ArgumentParser(
        description='mul C++ Style Linter - auto-corrects coding convention violations',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=__doc__
    )
    parser.add_argument('files', nargs='*', help='Files to lint')
    parser.add_argument('--dir', '-d', help='Directory to lint')
    parser.add_argument('--recursive', '-r', action='store_true',
                        help='Recursively lint directories')
    parser.add_argument('-i', '--in-place', action='store_true',
                        help='Edit files in-place (default: output to stdout)')
    parser.add_argument('--quiet', '-q', action='store_true',
                        help='Only print summary (with -i) or suppress diagnostics')

    # Optional corrections (code identifier changes)
    parser.add_argument('--fun-name', action='store_true',
                        help='Correct function naming (snake_case)')
    parser.add_argument('--var-name', action='store_true',
                        help='Correct variable naming (camelCase)')
    parser.add_argument('--cls-name', action='store_true',
                        help='Correct class/struct naming (PascalCase)')

    # Optional corrections (formatting)
    parser.add_argument('--line-len', action='store_true',
                        help='Attempt to fix long lines (experimental)')
    parser.add_argument('--bracket', action='store_true',
                        help='Correct open bracket placement')
    parser.add_argument('--pp-indent', action='store_true',
                        help='Correct preprocessor directive indentation')

    args = parser.parse_args()

    # Collect files to lint
    files_to_lint = list(args.files) if args.files else []
    if args.dir:
        files_to_lint.extend(find_files(args.dir, args.recursive))

    if not files_to_lint:
        parser.print_help()
        return 2

    # Lint all files
    total_changes = 0
    files_changed = 0
    had_error = False

    for filepath in files_to_lint:
        new_content, changes, error = lint_file(filepath, args)

        if error:
            print(f"Error reading {filepath}: {error}", file=sys.stderr)
            had_error = True
            continue

        if changes:
            files_changed += 1
            total_changes += len(changes)

        if args.in_place:
            # Edit in-place mode
            if not changes:
                continue

            if not args.quiet:
                print(f"{filepath}: {len(changes)} change(s)", file=sys.stderr)
                for change in changes:
                    print(change, file=sys.stderr)

            try:
                with open(filepath, 'w', encoding='utf-8') as f:
                    f.write(new_content)
            except IOError as e:
                print(f"Error writing {filepath}: {e}", file=sys.stderr)
                had_error = True
        else:
            # Output to stdout (like clang-format)
            if not args.quiet and changes:
                # Print diagnostics to stderr
                for change in changes:
                    print(f"{filepath}:{change.line}: [{change.rule}] {change.description}",
                          file=sys.stderr)
            # Print corrected content to stdout
            print(new_content, end='')

    # Print summary for in-place mode
    if args.in_place:
        print(f"\nLinted {len(files_to_lint)} file(s): "
              f"{files_changed} file(s) changed, {total_changes} total change(s)",
              file=sys.stderr)

    if had_error:
        return 2
    return 1 if files_changed > 0 else 0


if __name__ == '__main__':
    sys.exit(main())
