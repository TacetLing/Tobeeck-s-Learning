sts costs/profiles.json --policy ..\..\solve.py
{
  "case": "cases\\aligned16-client.json",
  "profile_kind": "measured_whole_frame_mean",
  "cost_profile": "voicechat_whole_frame_mean",
  "costs_sha256": "16c5b719208fed86457108e0e4b5c786f6cdd99ad7a812ed7989900a7a64f5e4",
  "synthetic_cost_adjustment": {
    "scale": 1.0,
    "batch_overhead_ms": 0.0
  },
  "session_subset_rule": "all sessions",
  "policy_calls": 22001,
  "policy_wall_ms": 2110.0104,
  "scope": "finite deterministic CPU replay, not a real-service capacity certificate",
  "tasks": 22000,
  "sessions": 16,
  "batches": 1375,
  "all_deadlines_met": true,
  "deadline_misses": 0,
  "deadline_miss_fraction": 0.0,
  "worst_session_miss_fraction": 0.0,
  "latency_mean_ms": 54.64109986453154,
  "latency_p95_ms": 55.198092149301374,
  "latency_max_ms": 77.36371914930555,
  "worst_tail_latency_slope_ms_per_s": 0.0004357132712471218,
  "latency_tail_minus_head_ms": -0.1560165877291695,
  "work_ms": 74406.36383029401,
  "input_window_ms": 110001.17881,
  "finite_work_ratio": 0.6764142406038458,
  "offered_frames_per_s": 199.99785673205915,
  "on_time_frames_per_s": 199.99785673205915,
  "makespan_busy_fraction": 0.676573456811423,
  "max_outstanding_tasks_including_running": 16,
  "batch_size_histogram": {
    "16": 1375
  },
  "drain_past_last_deadline_ms": 0
}




PS C:\Users\wangj\Downloads\phase-scheduling-core-materials\phase-scheduling-core-materials\phase-scheduling-testdata-20261204-v4\phase-scheduling-testdata-20261204-v4> python phase_scheduling_eval.py --case controlled/clusters-202612040.json --sessions 18 --costs costs/profiles.json --policy ..\..\solve.py
{
  "case": "controlled\\clusters-202612040.json",
  "profile_kind": "measured_whole_frame_mean",
  "cost_profile": "voicechat_whole_frame_mean",
  "costs_sha256": "16c5b719208fed86457108e0e4b5c786f6cdd99ad7a812ed7989900a7a64f5e4",
  "synthetic_cost_adjustment": {
    "scale": 1.0,
    "batch_overhead_ms": 0.0
  },
  "session_subset_rule": "sorted recorded ID prefix",
  "policy_calls": 15751,
  "policy_wall_ms": 312.0766,
  "scope": "finite deterministic CPU replay, not a real-service capacity certificate",
  "tasks": 27000,
  "sessions": 18,
  "batches": 2251,
  "all_deadlines_met": true,
  "deadline_misses": 0,
  "deadline_miss_fraction": 0.0,
  "worst_session_miss_fraction": 0.0,
  "latency_mean_ms": 64.06124544460451,
  "latency_p95_ms": 77.77892419873388,
  "latency_max_ms": 79.08738782899309,
  "worst_tail_latency_slope_ms_per_s": 0.0014394501750493555,
  "latency_tail_minus_head_ms": 0.0005520480204381784,
  "work_ms": 108676.5419624079,
  "input_window_ms": 120079.49818962299,
  "finite_work_ratio": 0.9050382754830624,
  "offered_frames_per_s": 224.85103957848887,
  "on_time_frames_per_s": 224.85103957848887,
  "makespan_busy_fraction": 0.9052953179049753,
  "max_outstanding_tasks_including_running": 18,
  "batch_size_histogram": {
    "6": 751,
    "9": 1,
    "15": 1499
  },
  "drain_past_last_deadline_ms": 0
}



261204-v4\phase-scheduling-testdata-20261204-v4> python -c "import json; from pathlib import Path; me=json.load(open('my_controlled_result.json')); ref=json.load(open('capacity-reference.json')); b={}; [b.setdefault(Path(s['case']).name,{}) .__setitem__(s['policy'],s['largest_tested_passing_n']) for s in ref['summaries']]; [print(Path(s['case']).name.ljust(25), 'solve.py =', s['largest_tested_passing_n'], ' | baselines =', b.get(Path(s['case']).name)) for s in me['summaries']]"
aligned-202612040.json    solve.py = 32  | baselines = {'timer-0.0ms': 32, 'timer-4.0ms': 32, 'timer-12.0ms': 26, 'timer-20.0ms': 20}
spread-202612040.json     solve.py = 13  | baselines = {'timer-0.0ms': 13, 'timer-4.0ms': 13, 'timer-12.0ms': 13, 'timer-20.0ms': 13}
random-202612040.json     solve.py = 13  | baselines = {'timer-0.0ms': 12, 'timer-4.0ms': 13, 'timer-12.0ms': 12, 'timer-20.0ms': 12}
clusters-202612040.json   solve.py = 18  | baselines = {'timer-0.0ms': 12, 'timer-4.0ms': 12, 'timer-12.0ms': 12, 'timer-20.0ms': 13}
isolated-202612040.json   solve.py = 15  | baselines = {'timer-0.0ms': 12, 'timer-4.0ms': 13, 'timer-12.0ms': 15, 'timer-20.0ms': 15}
wrap-202612040.json       solve.py = 32  | baselines = {'timer-0.0ms': 15, 'timer-4.0ms': 32, 'timer-12.0ms': 26, 'timer-20.0ms': 20}
uneven-202612040.json     solve.py = 13  | baselines = {'timer-0.0ms': 12, 'timer-4.0ms': 12, 'timer-12.0ms': 12, 'timer-20.0ms': 12}