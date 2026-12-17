window.BENCHMARK_DATA = {
  "lastUpdate": 1797492778887,
  "repoUrl": "https://github.com/metacall/plthook",
  "entries": {
    "plthook (ubuntu-latest)": [
      {
        "commit": {
          "author": {
            "email": "vic798@gmail.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "committer": {
            "email": "vic798@gmail.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "distinct": true,
          "id": "939c205952bc0c7f3c02ce80f3abb2f3d38676f5",
          "message": "ci: keep a history of the benchmarks and compare pull requests with it.\n\nOn pushes to master, a publish job stores the results of each platform\nwith github-action-benchmark in benchmark/<os> of the gh-pages branch:\ndata.js keeps every run and index.html charts each case over time. It\ncreates the branch on the first run, stores what is available even if a\nbenchmark failed, and pushes once at the end, with write access only in\nthat job.\n\nOn pull requests, each benchmark job compares its results with the last\nones of master in that history and writes the comparison to the job\nsummary, flagging a case more than twice as slow without failing and\nwithout storing anything.",
          "timestamp": "2026-12-17T08:00:51+01:00",
          "tree_id": "df53429ce1f62ab858eadd8ee351a066bc953de7",
          "url": "https://github.com/metacall/plthook/commit/939c205952bc0c7f3c02ce80f3abb2f3d38676f5"
        },
        "date": 1797491795839,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 42.66,
            "unit": "us/iter",
            "extra": "iterations: 2240\ncpu: 42.66 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 42.213,
            "unit": "us/iter",
            "extra": "iterations: 2379\ncpu: 42.209 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 42.076,
            "unit": "us/iter",
            "extra": "iterations: 2380\ncpu: 42.071 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 169.76,
            "unit": "ns/iter",
            "extra": "iterations: 593978\ncpu: 169.761 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 22.731,
            "unit": "ns/iter",
            "extra": "iterations: 4655611\ncpu: 22.729 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 5100.979,
            "unit": "ns/iter",
            "extra": "iterations: 19962\ncpu: 5097.487 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 5461.813,
            "unit": "ns/iter",
            "extra": "iterations: 18436\ncpu: 5460.458 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.181,
            "unit": "ms/iter",
            "extra": "iterations: 549\ncpu: 0.181 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 29.708,
            "unit": "ms/iter",
            "extra": "iterations: 4\ncpu: 29.706 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 424.42,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 424.416 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 6623.747,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 6623.159 ms\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "vic798@gmail.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "committer": {
            "email": "vic798@gmail.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "distinct": true,
          "id": "939c205952bc0c7f3c02ce80f3abb2f3d38676f5",
          "message": "ci: keep a history of the benchmarks and compare pull requests with it.\n\nOn pushes to master, a publish job stores the results of each platform\nwith github-action-benchmark in benchmark/<os> of the gh-pages branch:\ndata.js keeps every run and index.html charts each case over time. It\ncreates the branch on the first run, stores what is available even if a\nbenchmark failed, and pushes once at the end, with write access only in\nthat job.\n\nOn pull requests, each benchmark job compares its results with the last\nones of master in that history and writes the comparison to the job\nsummary, flagging a case more than twice as slow without failing and\nwithout storing anything.",
          "timestamp": "2026-12-17T08:00:51+01:00",
          "tree_id": "df53429ce1f62ab858eadd8ee351a066bc953de7",
          "url": "https://github.com/metacall/plthook/commit/939c205952bc0c7f3c02ce80f3abb2f3d38676f5"
        },
        "date": 1797492778807,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 42.66,
            "unit": "us/iter",
            "extra": "iterations: 2240\ncpu: 42.66 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 42.213,
            "unit": "us/iter",
            "extra": "iterations: 2379\ncpu: 42.209 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 42.076,
            "unit": "us/iter",
            "extra": "iterations: 2380\ncpu: 42.071 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 169.76,
            "unit": "ns/iter",
            "extra": "iterations: 593978\ncpu: 169.761 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 22.731,
            "unit": "ns/iter",
            "extra": "iterations: 4655611\ncpu: 22.729 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 5100.979,
            "unit": "ns/iter",
            "extra": "iterations: 19962\ncpu: 5097.487 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 5461.813,
            "unit": "ns/iter",
            "extra": "iterations: 18436\ncpu: 5460.458 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.181,
            "unit": "ms/iter",
            "extra": "iterations: 549\ncpu: 0.181 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 29.708,
            "unit": "ms/iter",
            "extra": "iterations: 4\ncpu: 29.706 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 424.42,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 424.416 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 6623.747,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 6623.159 ms\nthreads: 1"
          }
        ]
      }
    ]
  }
}