"""Selected native declarations and borrow policy shared by the change bindings."""
from common import ROOT

HEADER = "rgn/planning/search_change_page.h"
INPUT_HEADER = ROOT / "modules/rgn-kernel/include" / HEADER
REVISION = "rgn::SourceRevision"
STATISTICS = "rgn::SearchChangeStatistics"
BUILD_STATUS = "rgn::SearchChangeStatus"
PAGE = "rgn::SearchChangePage"
PAGE_STATUS = "rgn::SearchChangePageStatus"
STATE = "rgn::SearchState"
STATE_SPAN = "std::span<const SearchState>"
SCALARS = ("std::size_t", "std::uint64_t")


def declarations(header):
    return {name: header for name in (REVISION, STATISTICS, BUILD_STATUS, PAGE, PAGE_STATUS)}


def validate_page(frontend, header, nodes):
    state = frontend.declaration(STATE, header)
    fields = [(node["name"], node["type"]["qualType"]) for node in state["inner"]
              if node["kind"] == "FieldDecl"]
    if fields != [("value", "std::uint64_t")]:
        raise RuntimeError("State ID array policy changed")
    if nodes[PAGE] != ("record", [("status", PAGE_STATUS), ("work", "std::uint64_t"),
                                 ("states", STATE_SPAN)]):
        raise RuntimeError("Page lifetime/cap policy changed")
