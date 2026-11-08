"""Development-only adaptation of an explicitly fetched, pinned Recast subset.

No network, build hook or runtime generation. Input Git blobs are verified;
the result retains upstream notices and records every adapted file's digest.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
REVISION = "6dc1667f580357e8a2154c28b7867bea7e8ad3a7"
NAMESPACE = "rgn::ground_backend"
CHECK = "::rgn::ground_detail::recastCheckpoint()"


def mask(text):
    pattern = r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\''
    return re.sub(pattern, lambda m: re.sub(r"[^\n]", " ", m.group()), text)


def close(text, start, opening, closing):
    depth = 0
    for position in range(start, len(text)):
        depth += text[position] == opening
        depth -= text[position] == closing
        if depth == 0:
            return position
    raise ValueError("Unbalanced source")


def checkpoints(text):
    code = mask(text)
    cleanup = []
    for match in re.finditer(r"(?:~\w+\s*\([^)]*\)|void\s+rcFree\w+\s*\([^)]*\))\s*\{", code):
        begin = code.index("{", match.start())
        cleanup.append((begin, close(code, begin, "{", "}")))
    edits = []
    for match in re.finditer(r"\b(for|while)\s*\(", code):
        if any(begin < match.start() < end for begin, end in cleanup):
            continue  # Cleanup must remain noexcept and independent of credits.
        begin = code.index("(", match.start())
        end = close(code, begin, "(", ")")
        left, right = begin + 1, end
        if match[1] == "for":
            level, separators = 0, []
            for position in range(begin + 1, end):
                if code[position] == "(": level += 1
                elif code[position] == ")": level -= 1
                elif code[position] == ";" and level == 0: separators.append(position)
            if len(separators) != 2:
                raise ValueError("Expected a classic upstream for loop")
            left, right = separators[0] + 1, separators[1]
        condition = text[left:right] if code[left:right].strip() else "true"
        edits.append((left, right, f"({CHECK}, ({condition}))"))
    for left, right, replacement in reversed(edits):
        text = text[:left] + replacement + text[right:]
    return text, len(edits)


def adapt(name, text):
    count = 0
    if name == "RecastFilter.cpp":
        start = text.index("void rcFilterWalkableLowHeightSpans(")
        body = text.index("{", start)
        end = close(mask(text), body, "{", "}")
        function = text[start:end + 1]
        function = function.replace("void rcFilterWalkableLowHeightSpans(",
                                    "int rcFilterAndCountWalkableSpans(")
        old = "\tconst int MAX_HEIGHT = 0xffff;"
        assert function.count(old) == 1
        function = function.replace(old, old + """
	// RGN: reuse this pass to validate the compact representation and count
	// allocation inputs. For C columns and S raw spans this retains O(C+S)
	// traversal and O(1) scratch, eliminating two more full scans.
	constexpr int maximumSpanIndex = (1 << 24) - 1;
	int spanCount = 0;""")
        old = "\t\t\tfor (rcSpan* span ="
        assert function.count(old) == 1
        function = function.replace(old, "\t\t\tint columnSpans = 0;\n" + old)
        old = "\t\t\t\t\tspan->area = RC_NULL_AREA;\n\t\t\t\t}"
        assert function.count(old) == 1
        function = function.replace(old, old + """
				else if (span->area != RC_NULL_AREA)
				{
					if (++columnSpans > RC_NOT_CONNECTED || ++spanCount > maximumSpanIndex)
						throw ::rgn::ground_detail::BackendStop::numericRange;
				}""")
        text = text[:start] + function[:-1] + "\treturn spanCount;\n}" + text[end + 1:]
    if name == "Recast.cpp":
        start = text.index("int rcGetHeightFieldSpanCount(")
        end = text.index("bool rcBuildCompactHeightfield(", start)
        text = text[:start] + text[end:]
        old = "const rcHeightfield& heightfield, rcCompactHeightfield& compactHeightfield)"
        assert text.count(old) == 1
        text = text.replace(old, "const rcHeightfield& heightfield, const int spanCount,\n"
                                 "                               rcCompactHeightfield& compactHeightfield)")
        old = "\tconst int spanCount = rcGetHeightFieldSpanCount(context, heightfield);\n"
        assert text.count(old) == 1
        text = text.replace(old, "")
    if name == "Recast.h":
        start = text.index("/// Returns the number of spans contained in the specified heightfield.")
        end = text.index("/// @}", start)
        text = text[:start] + text[end:]
        old = "void rcFilterWalkableLowHeightSpans("
        assert text.count(old) == 1
        text = text.replace(old, "/// @returns Checked count of surviving walkable spans for compaction.\n"
                                 "int rcFilterAndCountWalkableSpans(")
        old = "const rcHeightfield& heightfield, rcCompactHeightfield& compactHeightfield);"
        assert text.count(old) == 1
        text = text.replace(old, "const rcHeightfield& heightfield, int spanCount,\n"
                                 "                               rcCompactHeightfield& compactHeightfield);")
        old = "/// @param[out]\t\tcompactHeightfield\tThe resulting compact heightfield."
        assert text.count(old) == 1
        text = text.replace(old, "/// @param[in]      spanCount           Count from rcFilterAndCountWalkableSpans on this unchanged field.\n" + old)
        old = "\trcSpan* freelist;\t///< The next free span.\n"
        assert text.count(old) == 1
        text = text.replace(old, old + "\tint usedPoolSlots{};\t///< Issued slots in the current span pool.\n")
    if name == "RecastRasterization.cpp":
        start = text.index("\t// If necessary, allocate new page and update the freelist.")
        end = text.index("\n}\n", start)
        text = text[:start] + """\t// RGN: recycle merged spans before issuing a fresh slot. Each issue or
	// reuse is O(1) time and scratch outside the charged page allocation.
	// For P pages of B spans, storage is still O(P*B), with no O(B) writes
	// or traversal of unused slots when a page is acquired.
	if (hf.freelist)
	{
		rcSpan* span = hf.freelist;
		hf.freelist = span->next;
		return span;
	}
	if (!hf.pools || hf.usedPoolSlots == RC_SPANS_PER_POOL)
	{
		rcSpanPool* pool = (rcSpanPool*)rcAlloc(sizeof(rcSpanPool), RC_ALLOC_PERM);
		if (!pool)
			return NULL;

		pool->next = hf.pools;
		hf.pools = pool;
		hf.usedPoolSlots = 0;
	}
	return &hf.pools->items[hf.usedPoolSlots++];""" + text[end:]
    if name in {"RecastContour.cpp", "RecastRegion.cpp"}:
        entry = "tracePolygonContour" if name == "RecastContour.cpp" else "traceRegionContour"
        text, declarations = re.subn(r"static void walkContour\(", f"void {entry}(", text)
        assert declarations == 1, "Pinned contour entry changed"
        text = re.sub(r"\bwalkContour\(", entry + "(", text)
        old = "\tint iter = 0;\n\twhile (++iter < 40000)\n\t{"
        assert text.count(old) == 1, "Pinned contour cap changed"
        text = text.replace(old,
            "\t::rgn::ground_detail::ContourWalkBound walk(chf.spanCount);\n"
            "\twhile (true)\n\t{\n\t\twalk.step();")
        # A missing edge cannot turn an unfinished contour into success.
        start = text.index("void " + entry + "(")
        body = text.index("{", start)
        end = close(mask(text), body, "{", "}")
        function = text[start:end]
        function, missing = re.subn(r"// Should not happen\.\n([ \t]*)return;",
            r"// RGN: refuse inconsistent topology; output is unpublished.\n\1throw ::rgn::ground_detail::BackendStop::invalidTopology;",function)
        assert missing == 1, "Pinned unfinished contour return changed"
        text = text[:start] + function + text[end:]
        text = '#include "contour_walk.h"\n' + text
    if name == "RecastContour.cpp":
        old = 'ctx->log(RC_LOG_WARNING, "rcBuildContours: Expanding max contours'
        assert text.count(old) == 1, "Pinned capacity diagnostic changed"
        text = text.replace(old, 'ctx->log(RC_LOG_PROGRESS, "rcBuildContours: Expanding max contours')
        pattern = r"^([ \t]*)rcContour\* cont = &cset\.conts\[cset\.nconts\+\+\];$"
        def initialize(match):
            pad = match[1]
            return (pad + "// RGN: initialize cleanup-visible ownership before publishing this entry.\n"
                    + pad + "rcContour* cont = &cset.conts[cset.nconts];\n"
                    + pad + "*cont = rcContour{};\n" + pad + "++cset.nconts;")
        text, replacements = re.subn(pattern, initialize, text, flags=re.MULTILINE)
        assert replacements == 1, "Pinned contour ownership site changed"
    if name == "RecastRegion.cpp":
        start = text.index("// Struct to keep track of entries in the region table that have been changed.\n")
        end = text.index("static void expandRegions(", start)
        text = text[:start] + text[end:]
        old = "\trcTempVector<DirtyEntry> dirtyEntries;"
        assert text.count(old) == 1
        text = text.replace(old, """\t// RGN: selected slots stop carrying cell coordinates. Use their existing
	// storage as a FIFO of updates, published only after the neighbour sweep.
	// For Q queue slots and D updates, a sweep retains O(Q+D) time and uses
	// O(1) extra scratch instead of O(D), excluding growth of the input queue.
	using RegionUpdate = std::array<unsigned short, 2>;
	static_assert(std::numeric_limits<int>::digits == 31);
	static_assert(std::numeric_limits<unsigned short>::digits == 16);""")
        old = "\t\tdirtyEntries.clear();"
        assert text.count(old) == 1
        text = text.replace(old, "\t\tint firstUpdate = -1;\n\t\tint lastUpdate = -1;")
        old = ("\t\t\t\tstack[j].index = -1; // mark as used\n"
               "\t\t\t\tdirtyEntries.push_back(DirtyEntry(i, r, d2));")
        assert text.count(old) == 1
        text = text.replace(old, """\t\t\t\t// Only link slots already visited. All candidates still read the
				// same srcReg and srcDist as at the start of this sweep.
				stack[j] = LevelStackEntry(i, std::bit_cast<int>(RegionUpdate{r, d2}), -1);
				if (lastUpdate < 0)
					firstUpdate = j;
				else
					stack[lastUpdate].index = j;
				lastUpdate = j;""")
        start = text.index("\t\t// Copy entries that differ between src and dst")
        end = text.index("\t\tif (failed == stack.size())", start)
        text = text[:start] + """\t\t// Commit in queue order, restoring the consumed marker before reuse.
		while (firstUpdate >= 0)
		{
			LevelStackEntry& update = stack[firstUpdate];
			const auto [region, distance] = std::bit_cast<RegionUpdate>(update.y);
			srcReg[update.x] = region;
			srcDist[update.x] = distance;
			firstUpdate = update.index;
			update.index = -1;
		}

""" + text[end:]
        begin = text.index("\t// TODO: Figure better formula")
        end = text.index("\n", text.index("\tconst int expandIters = 8;", begin))
        text = text[:begin] + ("\t// RGN: fixed intermediate-level schedule of this retained watershed variant.\n"
            "\t// It is not a completion/work quota. At level zero, expansion converges\n"
            "\t// without an iteration cap; every loop still uses the caller's credits.\n"
            "\tconst int intermediateLevelPasses = 8;") + text[end:]
        text = text.replace("expandRegions(expandIters,", "expandRegions(intermediateLevelPasses,")
        text = text.replace("expandRegions(expandIters*8, 0,", "expandRegions(0, 0,")
    if name == "RecastAlloc.h":
        begin = text.index("/// A memory allocation function.")
        end = text.index("/// Allocates a memory block.", begin)
        text = text[:begin] + text[end:]
        begin = text.index("/// An implementation of operator new")
        end = text.index("/// Signed to avoid", begin)
        text = text[:begin] + text[end:]
        text = '#include <new>\n' + text
    text = re.sub(r"rcNewTag\(\),\s*", "", text)
    if name == "RecastAssert.h":
        notice = text[:text.index("#ifndef")]
        return ("// RGN adaptation: private assertions; no global override hook.\n" + notice
                + "#pragma once\n#include <cassert>\n#define rcAssert(expression) assert(expression)\n"), 0
    if name.endswith(".cpp"):
        text, count = checkpoints(text)
        text = '#include "recast_context.h"\n' + text
    for guard in ("RECAST_H", "RECASTALLOC_H"):
        text = text.replace(guard, "RGN_PRIVATE_" + guard)
    includes = re.findall(r"^\s*#\s*include[^\n]*", text, re.MULTILINE)
    if name == "RecastRegion.cpp":
        includes[1:1] = ["#include <array>", "#include <bit>", "#include <limits>"]
    text = re.sub(r"^\s*#\s*include[^\n]*", "", text, flags=re.MULTILINE)
    return ("// RGN adaptation: private namespace, standard placement new, bounded backend checkpoints.\n"
            + "\n".join(line.strip() for line in includes) + f"\nnamespace {NAMESPACE} {{\n"
            + text + f"\n}} // namespace {NAMESPACE}\n"), count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--replace", action="store_true", help="Replace a previously hash-verified adaptation")
    args = parser.parse_args()
    source = args.source.resolve(strict=True)
    spec = json.loads((source / "source.json").read_text(encoding="utf-8"))
    assert spec["revision"] == REVISION
    destination = ROOT / "modules/rgn-kernel/src/world/ground/recast"
    assert destination.resolve().is_relative_to(ROOT)
    destination.mkdir(parents=True, exist_ok=True)
    previous = (json.loads((destination / "manifest.json").read_text(encoding="utf-8"))
                if (destination / "manifest.json").exists() else {})
    expected = {row["path"]: row["sha256"] for row in previous.get("files", [])}
    records = []
    for row in spec["files"]:
        name = row["name"]
        assert Path(name).name == name and name.startswith("Recast")
        raw = (source / name).read_bytes()
        blob = hashlib.sha1(b"blob " + str(len(raw)).encode() + b"\0" + raw).hexdigest()
        assert blob == row["blob"], name
        text, count = adapt(name, raw.decode("utf-8"))
        data = text.encode("utf-8")
        path = destination / name
        if path.exists() and path.read_bytes() != data:
            if not args.replace or hashlib.sha256(path.read_bytes()).hexdigest() != expected.get(name):
                raise ValueError(f"Refusing to replace an unverified/different adaptation: {path}")
        if not path.exists() or path.read_bytes() != data:
            path.write_bytes(data)
        records.append({"path": name, "upstream_blob": blob,
                        "upstream_sha256": hashlib.sha256(raw).hexdigest(),
                        "sha256": hashlib.sha256(data).hexdigest(), "loop_checkpoints": count})
    licence = (ROOT / "test/fixtures/recast-v1.6.0/License.txt").read_bytes()
    assert hashlib.sha1(b"blob " + str(len(licence)).encode() + b"\0" + licence).hexdigest() == spec["license_blob"]
    license_path = destination / "License.txt"
    if not license_path.exists() or license_path.read_bytes() != licence:
        license_path.write_bytes(licence)
    records.append({"path": "License.txt", "upstream_blob": spec["license_blob"],
                    "sha256": hashlib.sha256(licence).hexdigest(), "loop_checkpoints": 0})
    manifest = {"repository": "https://github.com/recastnavigation/recastnavigation", "revision": REVISION,
        "tag": "v1.6.0", "adapter": "tools/ground/adapt_recast.py", "files": records,
        "excluded": ["Detour", "RecastLayers.cpp", "RecastMeshDetail.cpp", "RecastAlloc.cpp", "RecastAssert.cpp"],
        "changes": ["Private namespace and include guards", "Standard placement new",
                    "Private owned contour entry contracts for direct traversal regressions",
                    "Closed contour walks use the oriented-state bound and public work, never a silent fixed cap",
                    "Successful contour capacity growth is progress; incomplete geometry diagnostics still refuse",
                    "Document the fixed intermediate watershed schedule; base-level expansion remains uncapped",
                    "Commit watershed expansion updates in consumed queue slots without separate storage",
                    "Issue raster span slots on demand, reusing merged spans before growing the pool",
                    "No global allocator/assert override APIs", "Loop credits in cpp, cleanup excluded",
                    "Initialize contour ownership before publishing its count, including interrupted builds",
                    "Validate and count compact spans in the last height filter; compaction reuses that count"],
        "boundary": "Only the owning Ground adapter uses this private subset; no upstream public SDK API"}
    manifest_path = destination / "manifest.json"
    data = (json.dumps(manifest, indent=2) + "\n").encode("utf-8")
    if not manifest_path.exists() or manifest_path.read_bytes() != data:
        manifest_path.write_bytes(data)
    print(f"Adapted {len(records)} pinned files, {sum(row['loop_checkpoints'] for row in records)} loop checks")


if __name__ == "__main__":
    main()
