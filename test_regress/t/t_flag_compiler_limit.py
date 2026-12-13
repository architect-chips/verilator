#!/usr/bin/env python3
# DESCRIPTION: Verilator: Verilog Test driver/expect definition
#
# This program is free software; you can redistribute it and/or modify it
# under the terms of either the GNU Lesser General Public License Version 3
# or the Perl Artistic License Version 2.0.
# SPDX-FileCopyrightText: 2024 Wilson Snyder
# SPDX-License-Identifier: LGPL-3.0-only OR Artistic-2.0

import vltest_bootstrap

test.scenarios('vlt')
test.top_filename = "t/t_math_wide_inc.v"

test.compile(verilator_flags2=["--compiler-limit-optimizations 1", "-fno-inline-cfuncs"],
             make_flags=["OPT_FAST=-Os", "OPT_GLOBAL=-Os", "OPT_SLOW=-Os"])

test.file_grep_any(test.glob_some(test.obj_dir + "/*.cpp"),
                   r"VL_ATTR_LIMIT_OPTIMIZATIONS .*_nba_sequent")

test.execute()

test.passes()
