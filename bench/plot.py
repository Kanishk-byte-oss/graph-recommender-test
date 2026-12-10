"""Draws the graphs and the results table from the CSV files.
usage: python3 bench/plot.py [results-folder]"""
import csv, sys
from collections import defaultdict
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

folder = sys.argv[1] if len(sys.argv) > 1 else "results"

def load(name):
    with open(f"{folder}/{name}") as f:
        return list(csv.DictReader(f))

summary, raw, stab = load("summary.csv"), load("raw_timings.csv"), load("stability.csv")
STYLE = {"brute": ("#c2410c", "o", "Brute force"), "hash": ("#2563eb", "s", "Hash expansion"),
         "array": ("#0f766e", "^", "Array expansion"), "bfs_unranked": ("#6b7280", "x", "BFS unranked")}

def line_chart(experiment, xlabel, title, filename, column="median_ms", ylabel="Median time per query (ms)"):
    plt.figure(figsize=(7, 4))
    for method, (color, marker, label) in STYLE.items():
        rows = [r for r in summary if r["experiment"] == experiment and r["method"] == method]
        plt.plot([int(r["param"]) for r in rows], [float(r[column]) for r in rows],
                 color=color, marker=marker, label=label)
    plt.xscale("log", base=2); plt.yscale("log")
    ticks = sorted({int(r["param"]) for r in summary if r["experiment"] == experiment})
    plt.xticks(ticks, [f"{t//1000}k" if t >= 1000 else str(t) for t in ticks])
    plt.xlabel(xlabel); plt.ylabel(ylabel); plt.title(title)
    plt.grid(alpha=0.3); plt.legend(fontsize=8)
    plt.tight_layout(); plt.savefig(f"{folder}/{filename}", dpi=180); plt.close()

line_chart("size", "Number of users (average degree 20)", "Query time as the graph grows", "fig1_time_vs_size.png")
line_chart("density", "Average degree (5000 users)", "Query time as density grows", "fig2_time_vs_density.png")
line_chart("density", "Average degree (5000 users)", "Per-query heap allocation", "fig3_memory_vs_density.png",
           "peak_kib", "Peak KiB allocated during a query")

rows = [r for r in stab if r["graph"] == "uniform"]
x = [int(r["avg_degree"]) for r in rows]
plt.figure(figsize=(7, 4))
plt.plot(x, [float(r["ranked_top10_jaccard"]) for r in rows], "o-", color="#0f766e", label="Ranked by mutual count")
plt.plot(x, [float(r["unranked_top10_jaccard"]) for r in rows], "x-", color="#6b7280", label="Unranked (BFS order)")
plt.xscale("log", base=2); plt.xticks(x, x); plt.ylim(0, 1)
plt.xlabel("Average degree (5000 users)"); plt.ylabel("Top-10 overlap (Jaccard)")
plt.title("Ranking stability after removing 5% of edges"); plt.grid(alpha=0.3); plt.legend()
plt.tight_layout(); plt.savefig(f"{folder}/fig4_stability.png", dpi=180); plt.close()

runs = defaultdict(list)
for r in raw:
    runs[(r["experiment"], r["method"], r["param"])].append(f'{float(r["ms_per_query"]):.4f}')
with open(f"{folder}/results_table.md", "w") as out:
    out.write("# Full results table\n\nTimes are milliseconds per query. S = adjacency entries scanned by "
              "neighbour expansion (a property of the input).\nPeak KiB excludes the graph itself and the array "
              "method's persistent buffers (at least 5 bytes per user).\n\n")
    out.write("| Experiment | n | edges | Method | 7 repeated runs | Median | Peak KiB | Candidates | S | Status |\n")
    out.write("|---|---|---|---|---|---|---|---|---|---|\n")
    for r in summary:
        out.write(f'| {r["experiment"]} | {r["n"]} | {r["edges"]} | {r["method"]} | '
                  f'{", ".join(runs[(r["experiment"], r["method"], r["param"])])} | {float(r["median_ms"]):.4f} | '
                  f'{float(r["peak_kib"]):.1f} | {float(r["avg_candidates"]):.0f} | '
                  f'{float(r["avg_expansion_work"]):.0f} | {r["status"]} |\n')
print("graphs and results_table.md written to", folder)
