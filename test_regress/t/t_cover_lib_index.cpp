// -*- mode: C++; c-file-style: "cc-mode" -*-
// DESCRIPTION: Verilator: Coverage metadata interning regression
//
// This program is free software; you can redistribute it and/or modify it
// under the terms of either the GNU Lesser General Public License Version 3
// or the Perl Artistic License Version 2.0.
// SPDX-FileCopyrightText: 2026 Wilson Snyder
// SPDX-License-Identifier: LGPL-3.0-only OR Artistic-2.0

#include "verilated_cov.h"

#include <array>
#include <cstdio>
#include <string>
#include <thread>

// These require the above. Comment prevents clang-format moving them
#include "TestCheck.h"

int errors = 0;

static int32_t weight(const void* objectp) { return *static_cast<const int32_t*>(objectp); }

static std::string filename(const char* suffixp) {
    return std::string{VL_STRINGIFY(TEST_OBJ_DIR)} + "/" + suffixp;
}

static void insert(VerilatedCovContext* covp, uint64_t* countp, const std::string& comment,
                   const std::string& hier) {
    covp->_inserti(countp);
    covp->_insertf("coverage-index.sv", 42);
    covp->_insertp("comment", "replaced", "comment", comment.c_str(), "hier", hier.c_str());
    TEST_CHECK_EQ(*countp, 0);
}

int main() {
    VerilatedContext context;
    context.threads(1);
    VerilatedCovContext* const covp = context.coveragep();
    std::array<uint64_t, 256> counts{};
    for (unsigned i = 0; i < counts.size(); ++i) {
        insert(covp, &counts[i], "kept-event-" + std::to_string(i % 8),
               "top.g" + std::to_string(i % 3) + ".leaf");
        counts[i] = i + 1;
    }
    uint64_t escaped = 0;
    insert(covp, &escaped, "kept-\001\002\n\r\t'\\", "top.escaped");
    escaped = 0x123456789abcdef0ULL;
    std::array<uint64_t, 1024> discarded{};
    for (unsigned i = 0; i < discarded.size(); ++i) {
        insert(covp, &discarded[i], "discard-" + std::to_string(i), "growth");
        discarded[i] = i;
    }
    covp->clearNonMatch("kept-");
    uint32_t weighted = 0;
    int32_t currentWeight = 3;
    covp->_inserti(&weighted, &currentWeight, weight);
    covp->_insertf("coverage-index.sv", 43);
    covp->_insertp("comment", "weighted", "hier", "top.weighted");
    TEST_CHECK_EQ(weighted, 0);
    weighted = 17;
    covp->write(filename("coverage-index.dat"));
    covp->forcePerInstance(true);
    covp->write(filename("coverage-index-per-instance.dat"));
    covp->forcePerInstance(false);
    currentWeight = 0;
    covp->write(filename("coverage-index-weight-zero.dat"));
    // The weight callback reads currentWeight during write().
    // cppcheck-suppress redundantAssignment
    currentWeight = -3;
    covp->write(filename("coverage-index-weight-negative.dat"));
    // cppcheck-suppress redundantAssignment
    currentWeight = 3;
    std::array<std::thread, 2> writers;
    for (unsigned i = 0; i < writers.size(); ++i) {
        writers[i] = std::thread{[&, i] {
            covp->write(filename(("coverage-index-thread-" + std::to_string(i) + ".dat").c_str()));
        }};
    }
    for (auto& writer : writers) writer.join();
    covp->clearNonMatch("event-3");
    covp->write(filename("coverage-index-filter.dat"));
    covp->zero();
    covp->write(filename("coverage-index-zero.dat"));
    covp->clear();
    covp->write(filename("coverage-index-empty.dat"));
    insert(covp, &counts[0], "after-clear", "top.again");
    counts[0] = 29;
    covp->write(filename("coverage-index-reinsert.dat"));
    {
        VerilatedContext other;
        other.threads(1);
        insert(other.coveragep(), &counts[1], "other-context", "other.top");
        counts[1] = 31;
        other.coveragep()->write(filename("coverage-index-other.dat"));
    }
    covp->write(filename("coverage-index-reinsert-again.dat"));
    std::printf("*-* All Finished *-*\n");
    return errors ? 10 : 0;
}
