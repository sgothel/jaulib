/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright (c) 2026 Gothel Software e.K.
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
 * LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
 * OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
 * WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#include <jau/utf_common.hpp>

namespace {

    struct Range {
        uint32_t lo;
        uint32_t hi;
    };

    // NOLINTBEGIN(modernize-use-designated-initializers)

    // General categories Cc (control), Cs (surrogate), Co (private use),
    // Cf (format), Cn (unassigned, partial) and a few non-characters.
    // - https://www.unicode.org/versions/
    // - https://www.unicode.org/Public/16.0.0/ucd/extracted/DerivedGeneralCategory.txt
    // - https://www.unicode.org/Public/16.0.0/ucd/PropList.txt
    //
    // See build_tools/gen_unicode_nonprintable_table.cpp
    static constexpr auto not_printable_ranges_arr = std::to_array<Range>({
        { 0x000000, 0x00001F },  // C0 controls (Cc)
        { 0x00007F, 0x00009F },  // C1 controls (Cc), incl. DEL
        { 0x0000AD, 0x0000AD },  // SOFT HYPHEN (Cf)
        { 0x000378, 0x000379 },  // unassigned (Cn)
        { 0x00037F, 0x000383 },  // unassigned (Cn)
        { 0x000530, 0x000530 },  // unassigned (Cn) — verify vs. target UCD
        { 0x000600, 0x000605 },  // Arabic number signs (Cf)
        { 0x00061C, 0x00061C },  // ARABIC LETTER MARK (Cf)
        { 0x0006DD, 0x0006DD },  // ARABIC END OF TEXT MARK (Cf)
        { 0x00070F, 0x00070F },  // SYRIAC ABBREVIATION MARK (Cf)
        { 0x0008E2, 0x0008E2 },  // ARABIC RETURN SYMBOL (Cf)
        // { 0x001680, 0x001680 },  // DOUBT: Ogham space mark (Cf)
        { 0x00180E, 0x00180E },  // MONGOLIAN VOWEL SEPARATOR (Cf)
        // { 0x001FBF, 0x001FBF }, // DOUBT
        { 0x00200B, 0x00200F },  // ZWSP, ZWNJ, ZWJ, LRM, RLM (Cf)
        { 0x002028, 0x00202E },  // LS/PS (Zl/Zp) + bidi controls (Cf); 0x202F NNBSP (Zs) excluded
        { 0x002060, 0x00206F },  // word joiner, invisible operators, isolates (Cf); 0x2065 unassigned inside
        { 0x00D800, 0x00DFFF },  // surrogates (Cs)
        { 0x00E000, 0x00F8FF },  // private use, plane 0 (Co)
        { 0x00FDD0, 0x00FDEF },  // non-characters
        { 0x00FFF9, 0x00FFFB },  // interlinear annotation controls (Cf)
        { 0x00FFFE, 0x00FFFF },  // non-characters
        // { 0x01D173, 0x01D17A },  // DOUBT: musical format chars (Cf)
        { 0x0E0001, 0x0E0001 },  // LINE SEPARATOR (Cf)
        { 0x0E0020, 0x0E007F },  // language tags + cancel tag (Cf)
        { 0x0F0000, 0x0FFFFD },  // private use, plane 15 (Co)
        { 0x100000, 0x10FFFD },  // private use, plane 16 (Co)
    });
    // NOLINTEND(modernize-use-designated-initializers)

    constexpr std::span<const Range> not_printable_ranges{not_printable_ranges_arr};

    // Fail the build, not the test suite, if the invariant is ever broken.
    constexpr bool sorted_at_compile_time =
        std::ranges::is_sorted(
            not_printable_ranges,
            std::ranges::less{},
            &Range::lo);

    constexpr bool non_overlapping = [] {
        for (std::size_t i = 1; i < not_printable_ranges_arr.size(); ++i)
            if (not_printable_ranges_arr[i].lo <= not_printable_ranges_arr[i - 1].hi)
                return false;
        return true;
    }();

    static_assert(sorted_at_compile_time, "ranges must be sorted by lo");
    static_assert(non_overlapping, "ranges must not overlap");

    static bool contains(std::span<const Range> ranges, uint32_t cp) {
        // Ranges are sorted; binary search for the range containing cp.
        auto it = std::lower_bound(  // NOLINT(modernize-use-ranges)
        ranges.begin(), ranges.end(), cp,
        [](Range r, std::uint32_t v) { return r.hi < v; });
        return it != ranges.end() && it->lo <= cp && cp <= it->hi;
    }

}  // namespace

bool jau::utf::is_printable(uint32_t utf_codepoint) noexcept {
    using namespace jau::int_literals;
    // Must be a valid Unicode scalar value.
    if (utf_codepoint > 0x10FFFF_u32) {
        return false;
    }
    return !contains(not_printable_ranges, utf_codepoint);
}
