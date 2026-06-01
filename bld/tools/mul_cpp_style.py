#!/usr/bin/env python3
"""
mul C++ Style Module

Shared code between mul_cpp_style_chk.py and mul_cpp_lint.py.

See mul_cpp_style_lint.md for documentation.
"""

import os
import re
from dataclasses import dataclass
from enum import Enum
from typing import List, Tuple


class Severity(Enum):
    ERROR = "error"
    WARNING = "warning"
    INFO = "info"


@dataclass
class Violation:
    file: str
    line: int
    column: int
    severity: Severity
    rule: str
    message: str

    def __str__(self):
        return f"{self.file}:{self.line}:{self.column}: {self.severity.value}: [{self.rule}] {self.message}"


# File extensions to process
SOURCE_EXTENSIONS = ('.c', '.cpp', '.h', '.hpp', '.cc', '.cxx')

# Known root directories for include guard path matching
KNOWN_ROOTS = ['mul/', 'mxp/', 'boost/', 'playground/']

# STL-compatible iterator names that are allowed as snake_case classes
STL_ALLOWED_NAMES = {
    'iterator', 'const_iterator', 'reverse_iterator',
    'const_reverse_iterator', 'value_type', 'reference',
    'const_reference', 'pointer', 'const_pointer',
    'difference_type', 'size_type', 'iterator_category'
}


def find_files(directory: str, recursive: bool = False,
               extensions: Tuple[str, ...] = SOURCE_EXTENSIONS) -> List[str]:
    """Find all source files in a directory."""
    files = []
    if recursive:
        for root, _, filenames in os.walk(directory):
            for name in filenames:
                if name.endswith(extensions):
                    files.append(os.path.join(root, name))
    else:
        for name in os.listdir(directory):
            filepath = os.path.join(directory, name)
            if os.path.isfile(filepath) and name.endswith(extensions):
                files.append(filepath)
    return sorted(files)


def derive_include_guard_suffix(filepath: str) -> str:
    """Derive the expected include guard suffix from file path.

    e.g., mul/base/defs.h -> MUL_BASE_DEFS_H_
          some/path/mul/base/error.hpp -> MUL_BASE_ERROR_HPP_

    We match from the end of the path, looking for known prefixes like 'mul/', 'mxp/', etc.
    """
    # Normalize path separators
    path = filepath.replace('\\', '/')

    # Try to find a known root in the path
    for root in KNOWN_ROOTS:
        idx = path.find(root)
        if idx != -1:
            # Extract from the known root onwards
            rel_path = path[idx:]
            # Convert to guard name: replace / and . with _, uppercase, add trailing _
            guard = rel_path.replace('/', '_').replace('.', '_').upper()
            if not guard.endswith('_'):
                guard += '_'
            return guard

    # Fallback: use just the filename
    basename = os.path.basename(filepath)
    guard = basename.replace('.', '_').upper()
    if not guard.endswith('_'):
        guard += '_'
    return guard


def read_file_content(filepath: str) -> Tuple[str, str]:
    """Read file content, return (content, error_message).

    Returns empty error_message on success.
    """
    try:
        with open(filepath, 'r', encoding='utf-8', errors='replace') as f:
            return f.read(), ""
    except IOError as e:
        return "", str(e)


def is_include_guard_ifndef(line: str, next_line: str) -> Tuple[bool, str]:
    """Check if a #ifndef line is an include guard.

    Returns (is_guard, guard_name).
    """
    match = re.match(r'^\s*#\s*ifndef\s+(\w+)', line)
    if not match:
        return False, ""

    guard_name = match.group(1)
    define_match = re.match(r'^\s*#\s*define\s+(\w+)', next_line)
    if define_match and define_match.group(1) == guard_name:
        return True, guard_name

    return False, ""
