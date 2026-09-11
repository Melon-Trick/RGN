from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[4]
out = root / "build/stream-001-witness"
out.mkdir(exist_ok=True)
source = (root / "native/tests/ground_corpus_tests.cpp").read_text()
changes = {
    'if (!evidence.empty() && expected && actual)':
        'if (!evidence.empty() && !expected && actual && counts.extraRoutes == 0)',
    '!evidence.empty() && (index == 0 || index == 13)': '!evidence.empty()',
    'compare(reference, stream, goal, start, counts, mesh.triangles, "", timings);':
        'compare(reference, stream, goal, start, counts, mesh.triangles, file + "-reverse.json", timings);',
    '    ++counts.queries;': '''    if (!expected && actual && counts.extraRoutes == 0) {
        const auto origin = actual.path.points.front().position;
        const auto endpoint = actual.path.points.back().position;
        std::cerr << std::setprecision(9) << "witness=" << evidence
                  << " requested_start=" << start.x << ',' << start.y << ',' << start.z
                  << " actual_start=" << origin.x << ',' << origin.y << ',' << origin.z
                  << " requested_goal=" << goal.x << ',' << goal.y << ',' << goal.z
                  << " actual_goal=" << endpoint.x << ',' << endpoint.y << ',' << endpoint.z << '\\n';
    }
    ++counts.queries;''',
}
for before, after in changes.items():
    assert source.count(before) == 1, before
    source = source.replace(before, after)
probe = out / "probe.cpp"
probe.write_text(source)
exe = out / "probe"
command = ["c++", "-std=c++20", "-O3", "-DNDEBUG", "-DBEYONDTHESTARS_HAS_GROUND=1",
           "-DBEYONDTHESTARS_HAS_AVOIDANCE=1", "-Inative/include", "-Inative/tests", str(probe),
           "build/Linux/native-performance/native/libbeyond_the_stars_native.a", "-ldl", "-pthread", "-o", str(exe)]
subprocess.run(command, cwd=root, check=True)
with (out / "nav_test-walk.log").open("w") as log:
    subprocess.run([exe, root / "test/fixtures/recast-v1.6.0/nav_test.obj", "64", "walk", "42", out / "extra"],
                   cwd=root, stdout=log, stderr=subprocess.STDOUT, check=True, timeout=300)
