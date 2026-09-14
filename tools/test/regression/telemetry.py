"""Optional Linux process counters; diagnostic observations never excuse a failed gate."""

import sys

from .core import Report


def child_resources():
    import resource
    usage = resource.getrusage(resource.RUSAGE_CHILDREN)
    return {"user_cpu_ms": usage.ru_utime * 1000, "system_cpu_ms": usage.ru_stime * 1000,
            "voluntary_context_switches": usage.ru_nvcsw, "involuntary_context_switches": usage.ru_nivcsw,
            "minor_page_faults": usage.ru_minflt, "major_page_faults": usage.ru_majflt,
            "input_blocks": usage.ru_inblock, "output_blocks": usage.ru_oublock}


class ProcessResourceReport(Report):
    def __init__(self, output, **metadata):
        super().__init__(output, **metadata)
        if sys.platform != "linux":
            raise ValueError("Process resource diagnostics require Linux (including WSL)")
        self.data["process_resources_scope"] = (
            "RUSAGE_CHILDREN deltas around sequential commands, including reaped descendants; "
            "whole process, not an internal phase. CPU time can exceed wall time with threads. "
            "Context switches and CPU/wall gaps do not identify a host scheduling or frequency cause.")

    def run(self, name, command, timeout):
        before = child_resources()
        count = len(self.data["stages"])
        try:
            return super().run(name, command, timeout)
        finally:
            if len(self.data["stages"]) > count:
                after = child_resources()
                self.data["stages"][-1]["process_resources"] = {key: after[key] - value for key, value in before.items()}
                self.save()
