import json
import shlex
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent
BUILD = ROOT / 'build/Windows/editor'
COMMANDS = json.loads((BUILD / 'compile_commands.json').read_text(encoding='utf-8'))

def compile_shadow(relative, transform):
    source = ROOT / relative
    target = OUT / source.name
    target.write_text(transform(source.read_text(encoding='utf-8')), encoding='utf-8')
    entry = next(c for c in COMMANDS if c['file'] == source.as_posix())
    args = shlex.split(entry['command'])
    obj = target.with_suffix('.obj')
    args[args.index('-o') + 1] = str(obj)
    args[args.index('-c') + 1] = str(target)
    subprocess.run(args, cwd=BUILD, check=True)
    return obj

def query(text):
    text = text.replace('#include <optional>', '#include <chrono>\n#include <cstdio>\n#include <optional>')
    text = text.replace('const auto revision = volume.revision();', '''const auto started = std::chrono::steady_clock::now();
        const auto ms = [&] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count(); };
        const auto revision = volume.revision();''', 1)
    text = text.replace('budgetFailure = "volume search', 'const auto projectionMs = ms();\n        budgetFailure = "volume search', 1)
    text = text.replace('const PreparedPathQuery request{volume,', 'const auto hierarchyMs = ms();\n        const PreparedPathQuery request{volume,', 1)
    text = text.replace('if (result && options.postProcessing.maximumCorridorCells > 0)', 'const auto searchMs = ms();\n        if (result && options.postProcessing.maximumCorridorCells > 0)', 1)
    text = text.replace('return result;\n    } catch', '''std::fprintf(stderr, "QUERY projection=%.3f hierarchy=%.3f search=%.3f corridor=%.3f expanded=%zu status=%u\\n",
            projectionMs, hierarchyMs-projectionMs, searchMs-hierarchyMs, ms()-searchMs,
            result.path.expandedNodes, static_cast<unsigned>(result.status));
        return result;
    } catch''', 1)
    return text

def behavior(text):
    text = text.replace('#include <chrono>', '#include <chrono>\n#include <cstdio>')
    text = text.replace('return state.runnable;\n}', '''std::fprintf(stderr, "LEG query=%.3f remaining=%.3f runnable=%d\\n", state.queryMs,
        elapsedMilliseconds(started)-state.queryMs, static_cast<int>(state.runnable));
    return state.runnable;
}''', 1)
    return text

objects = [compile_shadow('native/src/planning/core/path_query_engine.cpp', query),
           compile_shadow('tools/editor/src/runner_behavior.cpp', behavior)]
ninja = (BUILD / 'build.ninja').read_text(encoding='utf-8')
block = ninja.split('build tools/editor/rgn.editor-report.exe:', 1)[1]
libs = next(line.split(' = ',1)[1] for line in block.splitlines() if line.startswith('  LINK_LIBRARIES = ')).split()
compiler = shlex.split(COMMANDS[0]['command'])[0]
subprocess.run([compiler, '-O3', '-DNDEBUG', str(BUILD / 'tools/editor/CMakeFiles/rgn.editor-report.dir/src/report_main.cpp.obj'),
                *map(str, objects), '-o', str(OUT / 'profile-report.exe'), *libs], cwd=BUILD, check=True)
print('Private profiled runner ready; production objects unchanged.')
