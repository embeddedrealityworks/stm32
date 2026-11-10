#pragma once

#include <groov/groov.hpp>

// Field access types, named as in the ST reference manuals. The write function
// tells Groov which value leaves a bit unchanged (its identity), so a write to
// one field skips the read-modify-write and never touches the others.
namespace erworks::stm32::common::access {

// Read-write: a partial write reads the register back (read-modify-write).
using rw = groov::w::replace;
// Read-only.
using ro = groov::read_only<groov::w::ignore>;
// Write-only; a partial write needs identities for the other fields.
using wo = groov::write_only<groov::w::replace>;

// Read, set by writing 1; writing 0 has no effect.
using rs    = groov::w::one_to_set;
// Read, clear by writing 1; writing 0 has no effect (status flags).
using rc_w1 = groov::w::one_to_clear;
// Read, clear by writing 0; writing 1 has no effect (status flags).
using rc_w0 = groov::w::zero_to_clear;

// Write-only, writing 1 sets something elsewhere; 0 has no effect (GPIO BSRR
// BS).
using w1s = groov::write_only<groov::w::one_to_set>;
// Write-only, writing 1 clears something elsewhere; 0 has no effect (GPIO BSRR
// BR, DMA IFCR, EXTI PR on families where it is write-only).
using w1c = groov::write_only<groov::w::one_to_clear>;

// Toggle by writing 1; writing 0 has no effect (USB EPR DTOG and STAT, "t" and
// "rt_w1" in the manuals). Groov has no set or clear for it: write the bits.
struct toggle_w1 {
  using id_spec = groov::m::zero;
};

using t = toggle_w1;

// shortcut: read-to-clear ("rc_r", e.g. USART DR, SPI DR) is not expressible
// in Groov; a read-modify-write of such a register clears it. Handled by the
// readAction checks in milestone 3.

} // namespace erworks::stm32::common::access
