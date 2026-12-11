// -*- mode: C++; c-file-style: "cc-mode" -*-
//
// This file ONLY is placed under the Creative Commons Public Domain.
// SPDX-FileCopyrightText: 2026 James Fang
// SPDX-License-Identifier: CC0-1.0

#include "verilated.h"
#include "verilated_vpi.h"

#include VM_PREFIX_INCLUDE

#include <cstdio>
#include <cstdlib>
#include <memory>

static void require(const bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "%%Error: %s\n", message);
        std::exit(1);
    }
}

#ifndef TEST_HIDDEN
static uint32_t readInt(const vpiHandle handle) {
    require(handle, "Missing read handle");
    s_vpi_value value{};
    value.format = vpiIntVal;
    vpi_get_value(handle, &value);
    return static_cast<uint32_t>(value.value.integer);
}
#endif

static vpiHandle writeInt(const vpiHandle handle, const uint32_t number) {
    s_vpi_value value{};
    value.format = vpiIntVal;
    value.value.integer = static_cast<PLI_INT32>(number);
    return vpi_put_value(handle, &value, nullptr, vpiNoDelay);
}

int main(int argc, char** argv) {
    const std::unique_ptr<VerilatedContext> contextp{new VerilatedContext};
    contextp->threads(1);
    contextp->commandArgs(argc, argv);
    const std::unique_ptr<VM_PREFIX> topp{new VM_PREFIX{contextp.get(), ""}};
    topp->clk = 0;
    topp->din = 0;
    topp->eval();
    const vpiHandle state = vpi_handle_by_name(const_cast<char*>("t.state"), nullptr);
    const vpiHandle input = vpi_handle_by_name(const_cast<char*>("TOP.din"), nullptr);
    const vpiHandle output = vpi_handle_by_name(const_cast<char*>("TOP.dout"), nullptr);
#ifdef TEST_HIDDEN
    require(!state, "Disabled visibility exposed internal state");
#else
    require(state, "Internal state must remain readable");
    require(vpi_get(vpiSize, state) == 15, "Read width changed");
    require(vpi_get(vpiSigned, state) == 0, "Read signedness changed");
#endif
    require(input && output, "Explicit writable ports are missing");
    require(vpi_get(vpiSize, output) == 65, "Wide output width changed");
    require(!vpi_handle_by_name(const_cast<char*>("t.lane.g"), nullptr),
            "Visibility exposed a genvar");
    const vpiHandle elaborated = vpi_handle_by_name(const_cast<char*>("t.lane[0].g"), nullptr);
#ifdef TEST_HIDDEN
    require(!elaborated, "Disabled visibility exposed an elaborated parameter");
#else
    require(elaborated && vpi_get(vpiType, elaborated) == vpiParameter,
            "Elaborated genvar must retain parameter metadata");
    require(readInt(elaborated) == 0, "Elaborated parameter value changed");
#endif
#ifndef TEST_HIDDEN
    const vpiHandle memory = vpi_handle_by_name(const_cast<char*>("t.memory"), nullptr);
    const vpiHandle lane = vpi_handle_by_name(const_cast<char*>("t.lane[1].shifted"), nullptr);
    require(memory && lane, "Array or generated-scope read handle disappeared");
#endif
    uint32_t expected = 0;
    uint32_t lfsr = 1;
    for (unsigned cycle = 0; cycle < 64; ++cycle) {
        lfsr = ((lfsr << 1) | (((lfsr >> 14) ^ (lfsr >> 13)) & 1)) & 0x7fff;
        topp->clk = 0;
        require(writeInt(input, lfsr), "Explicit writable input rejected a write");
        topp->eval();
        topp->clk = 1;
        topp->eval();
#ifndef TEST_HIDDEN
        const uint32_t previous = expected;
#endif
        expected = (expected + lfsr) & 0x7fff;
#ifndef TEST_HIDDEN
        require(readInt(state) == expected, "Sequential read value changed");
        const unsigned index = 1 + cycle % 3;
        const vpiHandle element = vpi_handle_by_index(memory, index);
        require(readInt(element) == ((previous + index) & 0x7f),
                "Array read or nonblocking update changed");
        vpi_release_handle(element);
        require(readInt(lane) == ((lfsr + 1) & 0x7f), "Generated-scope value changed");
#endif
        s_vpi_value value{};
        value.format = vpiVectorVal;
        vpi_get_value(output, &value);
        require(value.value.vector[0].aval == 0x23456789U, "Wide low word changed");
        require(value.value.vector[1].aval == ((lfsr << 3) | (expected << 18) | 1U),
                "Wide middle word changed");
        require(value.value.vector[2].aval == (expected >> 14), "Wide high bit changed");
#ifndef TEST_HIDDEN
        if (cycle == 31) {
#ifndef TEST_WRITABLE
            contextp->fatalOnVpiError(false);
#endif
            const vpiHandle result = writeInt(state, 0x1234);
#ifdef TEST_WRITABLE
            require(result, "Writable visibility lost precedence");
            expected = 0x1234;
#else
            s_vpi_error_info error{};
            require(!result && vpi_chk_error(&error) == vpiError,
                    "Read-only internal write was accepted");
            contextp->fatalOnVpiError(true);
#endif
            require(readInt(state) == expected, "Rejected write changed state");
        }
#endif
    }
    topp->final();
    std::puts("*-* All Finished *-*");
    return 0;
}
