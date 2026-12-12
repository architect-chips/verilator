#!/usr/bin/env python3
# DESCRIPTION: Verilator: Verilog Test driver/expect definition
#
# This program is free software; you can redistribute it and/or modify it
# under the terms of either the GNU Lesser General Public License Version 3
# or the Perl Artistic License Version 2.0.
# SPDX-FileCopyrightText: 2026 Wilson Snyder
# SPDX-License-Identifier: LGPL-3.0-only OR Artistic-2.0

import vltest_bootstrap

test.scenarios('vlt')
test.top_filename = 't/t_cover_lib.v'

test.compile(verilator_flags2=['--coverage', '--exe', test.pli_filename],
             make_flags=['CPPFLAGS_ADD=-DTEST_OBJ_DIR="' + test.obj_dir + '"'],
             make_top_shell=False,
             make_main=False)

test.execute()
for suffix in [
        '', '-per-instance', '-weight-zero', '-weight-negative', '-filter', '-zero', '-empty',
        '-reinsert', '-other'
]:
    test.files_identical_sorted(test.obj_dir + '/coverage-index' + suffix + '.dat',
                                't/t_cover_lib_index' + suffix.replace('-', '_') + '.out')
for suffix in ['-thread-0', '-thread-1']:
    test.files_identical(test.obj_dir + '/coverage-index.dat',
                         test.obj_dir + '/coverage-index' + suffix + '.dat')
test.files_identical(test.obj_dir + '/coverage-index-reinsert.dat',
                     test.obj_dir + '/coverage-index-reinsert-again.dat')

merged = test.obj_dir + '/merged.dat'
test.run(cmd=[
    os.environ['VERILATOR_ROOT'] + '/bin/verilator_coverage', '--write', merged,
    test.obj_dir + '/coverage-index.dat'
],
         verilator_run=True)
test.files_identical_sorted(merged, 't/t_cover_lib_index.out')

test.passes()
