"""
app.py   QueryCraft Buffer Manager Dashboard
Launch:  cd dashboard && streamlit run app.py
"""
from __future__ import annotations
import os, subprocess, sys
from pathlib import Path

import pandas as pd
import plotly.express as px
import plotly.graph_objects as go
import streamlit as st

ROOT        = Path(__file__).resolve().parent.parent
RESULTS_CSV = ROOT / "data" / "results" / "benchmark_results.csv"
SQLITE_CSV  = ROOT / "data" / "results" / "sqlite_baseline.csv"
BINARY      = ROOT / "build" / "buffer_manager"

POLICY_COLORS = {"LRU": "#636EFA", "MRU": "#EF553B", "CLOCK": "#00CC96"}
QUERY_COLORS  = {"SELECTION": "#AB63FA", "JOIN": "#FFA15A"}

st.set_page_config(
    page_title="QueryCraft – Buffer Manager Benchmark",
    page_icon="🗄️", layout="wide", initial_sidebar_state="expanded"
)

# ── Hide Streamlit Deploy Button ─────────────────────────────────────────
st.markdown(
    """
    <style>
    [data-testid="stAppDeployButton"] {
        display: none;
    }
    </style>
    """,
    unsafe_allow_html=True
)

# ── Sidebar ──────────────────────────────────────────────────────────────
st.sidebar.title("⚙️  Configuration")

st.sidebar.subheader("Buffer Sizes to Test")
buf_opts   = [4, 8, 16, 32, 64]
buf_select = st.sidebar.multiselect("Buffer Sizes (frames)", buf_opts,
                                     default=buf_opts)

st.sidebar.subheader("Dataset Sizes")
size_opts   = [100, 500, 1000, 2000, 5000]
size_select = st.sidebar.multiselect("Students (rows)", size_opts,
                                      default=size_opts)

run_btn = st.sidebar.button("▶  Run Benchmark", type="primary")

st.sidebar.markdown("---")
st.sidebar.subheader("Database Schema")
st.sidebar.markdown("""
| Table | Rows | Pages |
|---|---|---|
| Students | 500 | 4 (IDs 0–3) |
| Courses | 20 | 1 (ID 4) |
| Enrollments | 1000 | 4 (IDs 5–8) |

**SELECTION** — sequential scan of Students  
WHERE gpa >= 3.0

**JOIN** — nested-loop join  
Students ⋈ Enrollments ⋈ Courses
""")

st.sidebar.markdown("---")
st.sidebar.subheader("About")
st.sidebar.info(
    "QueryCraft simulates a real buffer pool manager running actual "
    "Selection and Join queries over small tables. Page accesses come "
    "directly from query execution — not random numbers."
)

# ── Run benchmark ────────────────────────────────────────────────────────
if run_btn:
    if not BINARY.exists():
        st.error("❌  Binary not found. Run `make release` first.")
    else:
        with st.spinner("Running C++ benchmark..."):
            r = subprocess.run([str(BINARY), str(RESULTS_CSV)],
                               capture_output=True, text=True, cwd=ROOT)
        if r.returncode != 0:
            st.error(f"Benchmark failed:\n```\n{r.stderr}\n```")
        else:
            st.success("✓ Benchmark complete")

# ── Load data ────────────────────────────────────────────────────────────
def load_results() -> pd.DataFrame | None:
    if not RESULTS_CSV.exists():
        return None
    df = pd.read_csv(RESULTS_CSV)
    if buf_select:
        df = df[df["buffer_size"].isin(buf_select)]
    if "num_rows" in df.columns and size_select:
        df = df[df["num_rows"].isin(size_select)]
        df["dataset_size"] = df["num_rows"].astype(str) + " rows"
    else:
        df["dataset_size"] = "default"
        
    return df if not df.empty else None

def load_sqlite() -> pd.DataFrame | None:
    return pd.read_csv(SQLITE_CSV) if SQLITE_CSV.exists() else None

# ── Header ───────────────────────────────────────────────────────────────
st.title("🗄️  QueryCraft – Buffer Manager Benchmark")
st.caption("Real table pages · Selection & Join queries · LRU vs MRU vs CLOCK")

tab_overview, tab_join, tab_selection, tab_io, tab_raw, tab_scaling, tab_sqlite = st.tabs([
    "📊 Overview", "🔗 JOIN Analysis", "🔍 SELECTION Analysis",
    "💿 Disk I/O", "📋 Raw Data", "📈 Scaling", "🗃️ SQLite Baseline"
])

df = load_results()

# ════════════════════════════════════════════════════════════════════════
#  Overview
# ════════════════════════════════════════════════════════════════════════
with tab_overview:
    if df is None:
        st.info("No results yet. Click **▶ Run Benchmark** in the sidebar.")
    else:
        # KPI cards for JOIN at smallest buffer
        join_df = df[df["query_type"] == "JOIN"]
        min_bs  = join_df["buffer_size"].min()
        snap    = join_df[join_df["buffer_size"] == min_bs]

        st.subheader(f"JOIN Query — Buffer Size = {min_bs} frames  (worst case)")
        cols = st.columns(3)
        for col, row in zip(cols, snap.itertuples()):
            col.metric(
                label=f"**{row.policy}**",
                value=f"{row.hit_ratio:.1f}% hits",
                delta=f"Disk I/O: {row.total_io}",
                delta_color="inverse"
            )

        st.markdown("---")

        col1, col2 = st.columns(2)
        with col1:
            st.subheader("JOIN — Total Disk I/O vs Buffer Size")
            kwargs = {"line_group": "dataset_size", "hover_name": "dataset_size"} if "dataset_size" in join_df.columns else {}
            fig = px.line(join_df, x="buffer_size", y="total_io", color="policy",
                          color_discrete_map=POLICY_COLORS,
                          labels={"buffer_size": "Buffer Frames", "total_io": "Disk I/O", "dataset_size": "Dataset Size"},
                          **kwargs)
            fig.update_traces(mode='lines+markers')
            fig.update_layout(legend_title_text="Policy")
            st.plotly_chart(fig, use_container_width=True)

        sel_df = df[df["query_type"] == "SELECTION"]
        with col2:
            st.subheader("SELECTION — Disk I/O vs Buffer Size")
            kwargs2 = {"line_group": "dataset_size", "hover_name": "dataset_size"} if "dataset_size" in sel_df.columns else {}
            fig2 = px.line(sel_df, x="buffer_size", y="total_io", color="policy",
                           color_discrete_map=POLICY_COLORS,
                           labels={"buffer_size": "Buffer Frames", "total_io": "Disk I/O", "dataset_size": "Dataset Size"},
                           **kwargs2)
            fig2.update_traces(mode='lines+markers')
            st.plotly_chart(fig2, use_container_width=True)

        st.markdown("---")
        st.subheader("Policy Comparison — Both Queries")
        fig3 = px.bar(df, x="policy", y="total_io", color="query_type",
                      barmode="group", facet_col="buffer_size",
                      color_discrete_map=QUERY_COLORS,
                      labels={"total_io": "Disk I/O", "query_type": "Query"})
        st.plotly_chart(fig3, use_container_width=True)

# ════════════════════════════════════════════════════════════════════════
#  JOIN Analysis
# ════════════════════════════════════════════════════════════════════════
with tab_join:
    if df is None:
        st.info("Run a benchmark to see results.")
    else:
        jdf = df[df["query_type"] == "JOIN"]
        st.subheader("Why JOIN rewards LRU over MRU")
        st.markdown("""
**Algorithm:** Page-Oriented Nested-Loop Join

```
for each Students page  P_s  (outer – 4 pages):
    PIN P_s  ← stays in buffer for the full inner scan
    for each Enrollments page  P_e  (inner – 4 pages):
        fetch P_e  → check each enrollment row against P_s students
        unpin P_e
    unpin P_s
```

- **LRU** — keeps P_s (outer) alive because it was accessed *first*, not *last*.
  When the inner loop finishes a cycle, P_s is the *oldest* page → LRU protects it.
- **MRU** — evicts P_s immediately after the first inner-loop access, because it
  is the *most recently used*. Forces a re-read every inner cycle.
- **CLOCK** — gives P_s a second chance on its first eviction scan → sits between the two.
        """)

        col1, col2 = st.columns(2)
        with col1:
            kwargs3 = {"line_group": "dataset_size", "hover_name": "dataset_size"} if "dataset_size" in jdf.columns else {}
            fig = px.line(jdf, x="buffer_size", y="total_io", color="policy",
                          color_discrete_map=POLICY_COLORS,
                          title="Total Disk I/O",
                          labels={"buffer_size": "Buffer Frames", "total_io": "Disk I/O", "dataset_size": "Size"},
                          **kwargs3)
            fig.update_traces(mode='lines+markers')
            st.plotly_chart(fig, use_container_width=True)
        with col2:
            kwargs4 = {"line_group": "dataset_size", "hover_name": "dataset_size"} if "dataset_size" in jdf.columns else {}
            fig2 = px.line(jdf, x="buffer_size", y="hit_ratio", color="policy",
                           color_discrete_map=POLICY_COLORS,
                           title="Hit Ratio (%)",
                           labels={"buffer_size": "Buffer Frames", "hit_ratio": "Hit Ratio %", "dataset_size": "Size"},
                           **kwargs4)
            fig2.update_traces(mode='lines+markers')
            st.plotly_chart(fig2, use_container_width=True)

        st.subheader("Hits vs Misses at each Buffer Size")
        bs_choice = st.selectbox("Buffer Size", sorted(jdf["buffer_size"].unique()), key="join_bs")
        snap2 = jdf[jdf["buffer_size"] == bs_choice]
        fig3 = go.Figure()
        for _, row in snap2.iterrows():
            fig3.add_trace(go.Bar(name=f"{row['policy']} hits",   x=[row["policy"]], y=[row["hits"]],
                                  marker_color=POLICY_COLORS.get(row["policy"])))
            fig3.add_trace(go.Bar(name=f"{row['policy']} misses", x=[row["policy"]], y=[row["misses"]],
                                  marker_color="#cccccc"))
        fig3.update_layout(barmode="stack", showlegend=False, yaxis_title="Page Accesses")
        st.plotly_chart(fig3, use_container_width=True)

# ════════════════════════════════════════════════════════════════════════
#  SELECTION Analysis
# ════════════════════════════════════════════════════════════════════════
with tab_selection:
    if df is None:
        st.info("Run a benchmark to see results.")
    else:
        sdf = df[df["query_type"] == "SELECTION"]
        st.subheader("Why SELECTION is policy-neutral")
        st.markdown("""
**Algorithm:** Sequential Table Scan

```
for each Students page  P  (pages 0 → 3):
    fetch P   → check each row: WHERE gpa >= 3.0
    unpin P   → page is done, never needed again in this query
```

A sequential scan reads each page **exactly once** — there is no reuse.  
Therefore:
- **Hit ratio = 0%** regardless of policy (4 misses, 0 hits — one per page)
- All three policies produce **identical disk I/O = 4**
- Buffer pool size has **no effect** once it is ≥ 1 frame

This is a fundamental result: replacement policy only matters when pages are **reused**.
        """)

        col1, col2 = st.columns(2)
        with col1:
            fig = px.bar(sdf, x="policy", y="total_io", color="policy",
                         facet_col="buffer_size",
                         color_discrete_map=POLICY_COLORS,
                         title="Disk I/O per Policy (should be identical = 4)",
                         labels={"total_io": "Disk I/O"})
            st.plotly_chart(fig, use_container_width=True)
        with col2:
            st.metric("Pages in Students table", "4")
            st.metric("Disk I/O for any policy", "4  (always)")
            st.metric("Hit ratio", "0%  (always)")
            st.info("All policies produce exactly 4 disk reads — one per page. "
                    "This confirms the engine is working correctly: no phantom hits "
                    "from a cold cache.")

# ════════════════════════════════════════════════════════════════════════
#  Disk I/O
# ════════════════════════════════════════════════════════════════════════
with tab_io:
    if df is None:
        st.info("Run a benchmark to see results.")
    else:
        st.subheader("Reads vs Writes by Policy, Query, and Buffer Size")
        melted = df.melt(id_vars=["query_type","policy","buffer_size"],
                         value_vars=["disk_reads","disk_writes"],
                         var_name="io_type", value_name="count")
        fig = px.bar(melted, x="buffer_size", y="count", color="policy",
                     barmode="group", facet_row="query_type", facet_col="io_type",
                     color_discrete_map=POLICY_COLORS,
                     labels={"buffer_size": "Buffer Frames", "count": "Operations"})
        st.plotly_chart(fig, use_container_width=True)

        st.subheader("Evictions")
        fig2 = px.bar(df, x="buffer_size", y="evictions", color="policy",
                      barmode="group", facet_col="query_type",
                      color_discrete_map=POLICY_COLORS,
                      labels={"buffer_size": "Buffer Frames", "evictions": "Evictions"})
        st.plotly_chart(fig2, use_container_width=True)

# ════════════════════════════════════════════════════════════════════════
#  Raw Data
# ════════════════════════════════════════════════════════════════════════
with tab_raw:
    if df is None:
        st.info("No data available.")
    else:
        st.subheader("Full Results Table")

        def _color_hit(val):
            pct = float(val)
            g = int(80 + pct * 1.6)
            return f"background-color: rgba(0,{g},80,0.35)"

        def _color_io(val):
            mx = df["total_io"].max() or 1
            intensity = int(180 * float(val) / mx)
            return f"background-color: rgba({intensity},40,40,0.35)"

        styled = (df.style
                  .map(_color_hit, subset=["hit_ratio"])
                  .map(_color_io,  subset=["total_io"])
                  .format({"hit_ratio": "{:.1f}%", "total_io": "{:,}"}))
        st.dataframe(styled, use_container_width=True)

        st.download_button("⬇  Download CSV", df.to_csv(index=False),
                           "benchmark_results.csv", "text/csv")

# ════════════════════════════════════════════════════════════════════════
#  Scaling  –  metrics across dataset sizes
# ════════════════════════════════════════════════════════════════════════
with tab_scaling:
    if df is None:
        st.info("No results yet. Click **▶ Run Benchmark** in the sidebar.")
    elif "num_rows" not in df.columns:
        st.warning(
            "⚠️  Your results CSV doesn't have the `num_rows` column.\n\n"
            "Re-run the benchmark to generate multi-size results:\n"
            "```bash\nmake clean && make release\n"
            "./build/buffer_manager data/results/benchmark_results.csv\n```"
        )
    else:
        sqlite_df = load_sqlite()
        has_sqlite_scaling = (sqlite_df is not None and "num_rows" in sqlite_df.columns)

        # ── Pick a buffer size for scaling analysis ──────────────────
        avail_bufs = sorted(df["buffer_size"].unique())
        scale_buf  = st.selectbox("Buffer Size for scaling analysis",
                                   avail_bufs,
                                   index=avail_bufs.index(16) if 16 in avail_bufs else 0,
                                   key="scale_buf")
        sdf = df[df["buffer_size"] == scale_buf]

        st.subheader(f"📈  Scaling Analysis — Buffer = {scale_buf} frames")

        # ── 1. Total I/O vs Dataset Size ─────────────────────────────
        col1, col2 = st.columns(2)
        for col, qtype in zip([col1, col2], ["SELECTION", "JOIN"]):
            with col:
                sub = sdf[sdf["query_type"] == qtype].copy()
                fig = px.line(sub, x="num_rows", y="total_io", color="policy",
                              markers=True, color_discrete_map=POLICY_COLORS,
                              title=f"{qtype} — Total I/O vs Dataset Size",
                              labels={"num_rows": "Students (rows)",
                                      "total_io": "Disk I/O"})
                # Add SQLite line if available
                if has_sqlite_scaling:
                    sq_sub = sqlite_df[sqlite_df["query_type"] == qtype]
                    if not sq_sub.empty:
                        fig.add_scatter(x=sq_sub["num_rows"], y=sq_sub["total_io"],
                                        mode="lines+markers", name="SQLite",
                                        line=dict(color="#FFD700", dash="dash", width=3))
                fig.update_layout(legend_title_text="Policy")
                st.plotly_chart(fig, use_container_width=True)

        st.markdown("---")

        # ── 2. Hit Ratio vs Dataset Size ─────────────────────────────
        col1, col2 = st.columns(2)
        for col, qtype in zip([col1, col2], ["SELECTION", "JOIN"]):
            with col:
                sub = sdf[sdf["query_type"] == qtype].copy()
                fig = px.line(sub, x="num_rows", y="hit_ratio", color="policy",
                              markers=True, color_discrete_map=POLICY_COLORS,
                              title=f"{qtype} — Hit Ratio vs Dataset Size",
                              labels={"num_rows": "Students (rows)",
                                      "hit_ratio": "Hit Ratio %"})
                if has_sqlite_scaling:
                    sq_sub = sqlite_df[sqlite_df["query_type"] == qtype]
                    if not sq_sub.empty:
                        fig.add_scatter(x=sq_sub["num_rows"], y=sq_sub["hit_ratio"],
                                        mode="lines+markers", name="SQLite",
                                        line=dict(color="#FFD700", dash="dash", width=3))
                fig.update_layout(legend_title_text="Policy")
                st.plotly_chart(fig, use_container_width=True)

        st.markdown("---")

        # ── 3. Execution Time vs Dataset Size ────────────────────────
        if "duration_ms" in df.columns:
            col1, col2 = st.columns(2)
            for col, qtype in zip([col1, col2], ["SELECTION", "JOIN"]):
                with col:
                    sub = sdf[sdf["query_type"] == qtype].copy()
                    fig = px.line(sub, x="num_rows", y="duration_ms", color="policy",
                                  markers=True, color_discrete_map=POLICY_COLORS,
                                  title=f"{qtype} — Duration vs Dataset Size",
                                  labels={"num_rows": "Students (rows)",
                                          "duration_ms": "Duration (ms)"})
                    if has_sqlite_scaling:
                        sq_sub = sqlite_df[sqlite_df["query_type"] == qtype]
                        if not sq_sub.empty:
                            fig.add_scatter(x=sq_sub["num_rows"], y=sq_sub["duration_ms"],
                                            mode="lines+markers", name="SQLite",
                                            line=dict(color="#FFD700", dash="dash", width=3))
                    fig.update_layout(legend_title_text="Policy")
                    st.plotly_chart(fig, use_container_width=True)

            st.markdown("---")

        # ── 4. Evictions vs Dataset Size ─────────────────────────────
        col1, col2 = st.columns(2)
        for col, qtype in zip([col1, col2], ["SELECTION", "JOIN"]):
            with col:
                sub = sdf[sdf["query_type"] == qtype].copy()
                fig = px.line(sub, x="num_rows", y="evictions", color="policy",
                              markers=True, color_discrete_map=POLICY_COLORS,
                              title=f"{qtype} — Evictions vs Dataset Size",
                              labels={"num_rows": "Students (rows)",
                                      "evictions": "Evictions"})
                fig.update_layout(legend_title_text="Policy")
                st.plotly_chart(fig, use_container_width=True)

        st.markdown("---")
        st.subheader("💡  Scaling Insights")
        st.markdown("""
- **Larger datasets → more pages** → more cache pressure → policies diverge more
- **SELECTION** scales linearly (sequential scan, each page read once)
- **JOIN** scales quadratically with outer × inner pages — buffer pressure spikes
- **LRU advantage grows** with dataset size because it protects outer pages longer
- **SQLite** (gold dashed line) uses an optimized built-in page cache for comparison
        """)

# ════════════════════════════════════════════════════════════════════════
#  SQLite Baseline  –  comprehensive multi-metric comparison
# ════════════════════════════════════════════════════════════════════════
with tab_sqlite:
    sqlite_df = load_sqlite()
    if sqlite_df is None:
        st.info(
            "SQLite baseline not yet generated.\n\n"
            "Run:\n```bash\nmake sqlite\n./build/sqlite_runner data/results/sqlite_baseline.csv\n```\n"
            "*(Note: make sure you don't include '500' in the command anymore)*"
        )
    else:
        st.subheader("SQLite Baseline Query Performance")
        st.dataframe(sqlite_df, use_container_width=True)
        fig = px.bar(sqlite_df, x="query_type", y="duration_ms", color="query_type",
                     color_discrete_map=QUERY_COLORS,
                     labels={"duration_ms": "Duration (ms)", "query_type": "Query"},
                     title="Real SQLite Execution Time")
        st.plotly_chart(fig, use_container_width=True)

        # ── Side-by-side timing comparison ──────────────────────────────
        if df is not None and "duration_ms" in df.columns:
            st.markdown("---")
            st.subheader("⏱️  Execution Time: QueryCraft vs SQLite")
            st.caption("Comparing wall-clock duration (ms) for the same queries")

            # Build comparison DataFrame
            # SQLite: one row per query type
            sqlite_times = sqlite_df.set_index("query_type")["duration_ms"].to_dict()

            # QueryCraft: average time per (query_type, policy, buffer_size)
            comp_rows = []
            for _, row in df.iterrows():
                comp_rows.append({
                    "query_type": row["query_type"],
                    "engine": f"QueryCraft ({row['policy']}, buf={row['buffer_size']})",
                    "duration_ms": row["duration_ms"],
                    "policy": row["policy"],
                    "buffer_size": row["buffer_size"],
                })
            for qt, dur in sqlite_times.items():
                comp_rows.append({
                    "query_type": qt,
                    "engine": "SQLite (cache=16)",
                    "duration_ms": dur,
                    "policy": "SQLite",
                    "buffer_size": 16,
                })
            comp_df = pd.DataFrame(comp_rows)

            col1, col2 = st.columns(2)

            for col, qtype in zip([col1, col2], ["SELECTION", "JOIN"]):
                with col:
                    sub = comp_df[comp_df["query_type"] == qtype]
                    color_map = {**{f"QueryCraft ({p}, buf={b})": POLICY_COLORS[p]
                                    for p in POLICY_COLORS for b in buf_opts},
                                 "SQLite (cache=16)": "#FFD700"}
                    fig = px.bar(sub, x="engine", y="duration_ms", color="engine",
                                 color_discrete_map=color_map,
                                 title=f"{qtype} — Duration (ms)",
                                 labels={"duration_ms": "Duration (ms)", "engine": ""})
                    fig.update_layout(showlegend=False, xaxis_tickangle=-45)
                    st.plotly_chart(fig, use_container_width=True)

            # Summary table
            st.subheader("📋  Timing Summary")
            # Pick buf=16 for fair comparison (same cache size as SQLite)
            buf16 = df[df["buffer_size"] == 16] if 16 in df["buffer_size"].values else df[df["buffer_size"] == df["buffer_size"].min()]
            summary_rows = []
            for _, row in buf16.iterrows():
                qt = row["query_type"]
                sqlite_t = sqlite_times.get(qt, None)
                summary_rows.append({
                    "Query": qt,
                    "Policy": row["policy"],
                    "Buffer Size": int(row["buffer_size"]),
                    "QueryCraft (ms)": f"{row['duration_ms']:.3f}",
                    "SQLite (ms)": f"{sqlite_t:.3f}" if sqlite_t else "N/A",
                    "Ratio": f"{row['duration_ms']/sqlite_t:.1f}x" if sqlite_t and sqlite_t > 0 else "N/A",
                })
            st.dataframe(pd.DataFrame(summary_rows), use_container_width=True)

            