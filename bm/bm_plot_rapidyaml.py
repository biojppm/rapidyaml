import sys
import os
import re
from copy import copy
import yaml
try:
    from yaml import CLoader as Loader, CDumper as Dumper
except ImportError:
    from yaml import Loader, Dumper
from filelock import FileLock

thisdir = os.path.dirname(os.path.abspath(__file__))
moddir = os.path.abspath(f"{thisdir}/../proj/c4proj/bm-xp")
sys.path.insert(0, moddir)
import bm_plot as bm
from bm_util import first

import matplotlib.pyplot as plt
import numpy as np
import pandas as pd
from dataclasses import dataclass
import prettytable
import subprocess
import shlex
import glob


rymlbmname = {
    "tree": {
        "parse": "ryml_yaml_tree_inplace_reuse_reserve",
        "emit" : "ryml_yaml_tree_str_reserve",
    },
    "ievt": {
        "emit": "ryml_yaml_ievt_str_reserve",
    },
    "ievt.resize": {
        "parse": "ryml_yaml_ievt_resize_inplace_reuse",
    },
    "ievt.noresize": {
        "parse": "ryml_yaml_ievt_noresize_inplace_reuse",
    },
}
aka = {
    "ryml_yaml_tree_inplace_reuse_reserve": "ryml.tree",
    "ryml_yaml_tree_str_reserve": "ryml.tree",
    "ryml_yaml_ievt_str_reserve": "ryml.ievt",
    "ryml_yaml_ievt_resize_inplace_reuse": "ryml.ievt_resize",
    "ryml_yaml_ievt_noresize_inplace_reuse": "ryml.ievt_noresize",
}
compiler_names = {
    'c++': 'gxx',
    'g++': 'gxx',
    'clang++': 'clangxx',
}


def get_function_benchmark_(libname, run: bm.BenchmarkRun):
    for i, rbm in enumerate(run.entries):
        if rbm.meta.library == libname:
            return i, rbm
    raise Exception(f"lib not found: {libname}. Existing: {[rbm.meta.function for rbm in run.entries]}")
def get_function_benchmark(libname, run: bm.BenchmarkRun):
    return get_function_benchmark_(libname, run)[1]

def filterout(li: list, filterout_indices: list):
    out = []
    for i in range(len(li)):
        if i not in filterout_indices:
            out.append(li[i])
    return out
def filterin(li: list, filterin_indices: list):
    out = []
    for i in filterin_indices:
        out.append(li[i])
    return out


_dbg = False
def dbg(*args, **kwargs):
    if _dbg:
        print(*args, **kwargs)


@dataclass
class ParseMeta:
    title: str
    library: str
    variant: str

    @classmethod
    def make(cls, bm_title: str):
        # eg:
        #-----------------------
        # PARSE
        #   bm_ryml_inplace_reuse
        #   bm_ryml_arena_reuse
        #   bm_ryml_inplace
        #   bm_ryml_arena
        #   bm_libyaml_arena
        #   bm_libyaml_arena_reuse
        #   bm_libfyaml_arena
        #   bm_yamlcpp_arena
        #   bm_rapidjson_arena
        #   bm_rapidjson_inplace
        #   bm_sajson_arena
        #   bm_sajson_inplace
        #   bm_jsoncpp_arena
        #   bm_nlohmann_arena
        #-----------------------
        # EMIT
        #   bm_ryml_str_reserve
        #   bm_ryml_str
        #   bm_ryml_ostream
        #   bm_fyaml_str_reserve
        #   bm_fyaml_str
        #   bm_fyaml_ostream
        #   bm_yamlcpp
        #   bm_rapidjson
        #   bm_jsoncpp
        #   bm_nlohmann
        if not hasattr(__class__, '_rx'):
            __class__._rx = re.compile(r'bm_(ryml|libyaml|libfyaml|fyaml|yamlcpp|rapidjson|sajson|jsoncpp|nlohmann)_?(.*)')
        rx = __class__._rx
        if not rx.fullmatch(bm_title):
            raise Exception(f"cannot understand bm title: {bm_title}")
        lib = rx.sub(r'\1', bm_title)
        variant = rx.sub(r'\2', bm_title)
        return cls(
            title=bm_title,
            library=lib,
            variant=variant,
        )

    @property
    def shortname(self):
        return f"{self.library}_{self.variant}"

    @property
    def shortparams(self):
        return "params"

    @property
    def shorttitle(self):
        return self.shortname

EmitMeta = ParseMeta


# -----------------------------------------------------------------------------

def add_cols(table, propdata, vals, vals_rel=None, vals_pc=None):
    hns = propdata.human_name_short
    table.add_column(hns, [f"{v_:7.2f}" for v_ in vals], align="r")
    hns = hns.replace(" (ms)", "")
    if vals_rel is not None:
        table.add_column(f"{hns}(x)", [f"{v_:5.2f}x" for v_ in vals_rel], align="r")
    if vals_pc is not None:
        table.add_column(f"{hns}(%)", [f"{v_:7.2f}%" for v_ in vals_pc], align="r")


def plot_bm_bars(bm_panel: bm.BenchmarkPanel,
                 getref,
                 panel_title_human: str,
                 outputfile_prefix: str):
    plot_bm_bars_(bm_panel, getref, panel_title_human, outputfile_prefix,
                 "-all", None)
    validnames = []
    for specval in rymlbmname.values():
        for v in specval.values():
            validnames.append(v)
    print("WTF 0", validnames)
    plot_bm_bars_(bm_panel, getref, panel_title_human, outputfile_prefix,
                 "-cmp", lambda name: (not name.startswith("ryml")) or (name in validnames))


def plot_bm_bars_(bm_panel: bm.BenchmarkPanel,
                 getref,
                 panel_title_human: str,
                 outputfile_prefix: str,
                 filter_suffix,
                 filter_bars):
    assert os.path.isabs(outputfile_prefix), outputfile_prefix
    shortnames = None
    if filter_bars is None:
        filterin_ = lambda li: li
        for run in bm_panel.runs:
            shortnames = [m.shorttitle for m in run.meta]
            break
    else:
        filterin_indices = []
        for run in bm_panel.runs:
            shortnames = [m.shorttitle for m in run.meta]
            for i, n in enumerate(shortnames):
                if filter_bars(n):
                    filterin_indices.append(i)
            break
        filterin_ = lambda li: filterin(li, filterin_indices)
        shortnames = [aka.get(n, n) for n in shortnames]
    shortnames = filterin_(shortnames)
    # make a comparison table
    atitle = lambda run: first(run.meta).shorttitle
    anchor = lambda run: f"{os.path.basename(outputfile_prefix)}-{atitle(run)}"
    anchorlink = lambda run: f"<pre><a href='#{anchor(run)}'>{atitle(run)}</a></pre>"
    with open(f"{outputfile_prefix}{filter_suffix}.txt", "w") as tablefile:
        with open(f"{outputfile_prefix}{filter_suffix}.md", "w") as mdfile:
            print(f"## {panel_title_human}\n\n<p>Data type benchmark results:</p>\n<ul>\n",
                  "\n".join([f"  <li>{anchorlink(run)}</li>" for run in bm_panel.runs]),
                  "</ul>\n\n", file=mdfile)
            for run in bm_panel.runs:
                table = prettytable.PrettyTable(title=f"{panel_title_human}")
                table.add_column("function", shortnames, align="l")
                for prop in ("mega_bytes_per_second", "cpu_time_ms"):
                    ref = getref(run)
                    bar_values = filterin_(list(run.extract_plot_series(prop)))
                    bar_values_rel = filterin_(list(run.extract_plot_series(prop, relative_to_entry=ref)))
                    bar_values_pc = filterin_(list(run.extract_plot_series(prop, percent_of_entry=ref)))
                    pd = bm_panel.first_run.property_plot_data(prop)
                    add_cols(table, pd, bar_values, bar_values_rel, bar_values_pc)
                print(table, "\n\n")
                print(table, "\n\n", file=tablefile)
                pfx_bps = f"{os.path.basename(outputfile_prefix)}{filter_suffix}-mega_bytes_per_second"
                pfx_cpu = f"{os.path.basename(outputfile_prefix)}{filter_suffix}-cpu_time_ms"
                print(f"""
<br/>
<br/>

---

<a id="{anchor(run)}"/>

### {panel_title_human}

* Interactive html graphs
  * [MB/s](./{pfx_bps}.html)
  * [CPU time](./{pfx_cpu}.html)

[![{outputfile_prefix}: MB/s](./{pfx_bps}.png)](./{pfx_bps}.png)
[![{outputfile_prefix}: CPU time](./{pfx_cpu}.png)](./{pfx_cpu}.png)

```
{table}
```
""", file=mdfile)
    # make plots
    for prop in ("mega_bytes_per_second", "cpu_time_ms"):
        ps, ps_ = [], []
        pd = bm_panel.first_run.property_plot_data(prop)
        bar_label = f"{pd.human_name_short}{pd.qty_type.comment}"
        outfilename = f"{outputfile_prefix}{filter_suffix}-{prop}"
        for run in bm_panel.runs:
            bar_names = shortnames
            bar_values = filterin_(list(run.extract_plot_series(prop)))
            runtitle = f"{outfilename}"
            # to save each bokeh plot separately and also
            # a grid plot with all of them, we have to plot
            # twice because bokeh does not allow saving twice
            # the same plot from multiple pictures.
            plotit = lambda: bm.plot_benchmark_run_as_bars(
                run,
                title=f"{panel_title_human}\n{bar_label}",
                bar_names=bar_names,
                bar_values=bar_values,
                bar_label=bar_label)
            # make one plot to save:
            p, p_ = plotit()
            bm._bokeh_save_html(f"{runtitle}.html", p)
            bm._plt_save_png(f"{runtitle}.png")
            bm._plt_clear()
            # and another to gather:
            p, p_ = plotit()
            ps.append(p)
            ps_.append(p_)
            bm._plt_clear()
        bm.bokeh_plot_many(ps, f"{outfilename}.html")



def plot_parse(dir_: str, filename, json_files):
    fcase = f"parse-{filename}"
    panel = bm.BenchmarkPanel(json_files, ParseMeta)
    ref = lambda bmrun: get_function_benchmark("yamlcpp", run=bmrun)
    plot_bm_bars(panel, ref,
                 f"parse benchmark: {filename}",
                 f"{dir_}/ryml-bm-{fcase}")


def plot_emit(dir_: str, filename, json_files):
    fcase = f"emit-{filename}"
    panel = bm.BenchmarkPanel(json_files, EmitMeta)
    ref = lambda bmrun: get_function_benchmark("yamlcpp", run=bmrun)
    plot_bm_bars(panel, ref,
                 f"emit benchmark: {filename}",
                 f"{dir_}/ryml-bm-{fcase}")



# -----------------------------------------------------------------------------

def plot_scatter_action(dir_: str, action: str, variant: str):
    datafile = f"{dir_}/ryml-bm-{action}-scatter-_specs.yml"
    with open(datafile) as filein:
        data = yaml.load(filein, Loader=Loader)
    values = {}
    getref = lambda bmrun: get_function_benchmark_("yamlcpp", run=bmrun)
    values[action] = {}
    if variant not in rymlbmname.keys():
        raise Exception(f"invalid variant: {variant}")
    if action not in rymlbmname[variant]:
        raise Exception(f"invalid action: {action}")
    if action == "emit":
        meta = EmitMeta
        title = "Emit comparison"
        names = {
            f'ryml.{variant}': rymlbmname[variant][action],
            'yamlcpp': 'yamlcpp'
        }
        if os.name != 'nt':
            names['fyaml'] = 'fyaml_str_reserve'
    elif action == "parse":
        meta = ParseMeta
        title = "Parse comparison"
        names = {
            f'ryml.{variant}': rymlbmname[variant][action],
            'yamlcpp': 'yamlcpp_arena',
            'libyaml': 'libyaml_arena_reuse',
        }
        if os.name != 'nt':
            names['fyaml'] = 'libfyaml_arena'
    else:
        raise Exception("unknown action")
    for r in data:
        assert len(r['json']) == 1
    json_files = [r['json'][0] for r in data]
    panel = bm.BenchmarkPanel(json_files, meta)
    run_names = sorted(panel.all_entry_names)
    dbg(action, "\n  ".join(run_names))
    assert len(run_names) == len(set(run_names)), run_names
    for index, (specs, panel_run) in enumerate(zip(data, panel.runs)):
        for propname, propvals in (('mega_bytes_per_second', list(panel_run.mega_bytes_per_second)),
                                   ('cpu_time_ms', list(panel_run.cpu_time_ms))):
            ref_index = getref(panel_run)[0]
            ref = propvals[ref_index]
            for runname in run_names:
                pos = None
                for i, rn in enumerate(panel_run.run_names):
                    if rn == runname:
                        pos = i
                        break
                if pos is None:
                    continue
                if values[action].get(propname) is None:
                    values[action][propname] = {}
                if values[action][propname].get(runname) is None:
                    values[action][propname][runname] = {
                        'files': [], 'sizes': [], 'libs': [],
                        'vals': [], 'pc': [], 'rel': []
                    }
                if specs['name'] in values[action][propname][runname]['files']:
                    raise Exception("repeated file?")
                values[action][propname][runname]['files'].append(specs['name'])
                values[action][propname][runname]['sizes'].append(specs['size'])
                #values[cmd][propname][runname]['libs'].append(panel_run.benchmarks[]meta.library)
                values[action][propname][runname]['vals'].append(propvals[i])
                values[action][propname][runname]['pc'].append(100.0 * (propvals[i] - ref) / ref)
                values[action][propname][runname]['rel'].append(propvals[i] / ref)
    for propname, propresults in values[action].items():
        with open(f"{dir_}/ryml-bm-{action}-scatter-{propname}-data.yml", "w") as fileout:
            yaml.dump(values[action][propname], fileout, Dumper=Dumper)
    #import pprint
    #pprint.pp(values[cmd])
    varspecs = {
        'vals': {
            'mega_bytes_per_second': {'ylabel': 'MB/s', 'title': 'MB/s (more is better)'},
            'cpu_time_ms': {'ylabel': 'CPU time, ms', 'title': 'CPU time (less is better)', 'ylog': True},
        },
        'pc': {
            'mega_bytes_per_second': {'ylabel': '% of yamlcpp', 'title': 'MB/s\nas % of yamlcpp (more is better)'},
            'cpu_time_ms': {'ylabel': '% of yamlcpp', 'title': 'CPU time\nas % of yamlcpp (less is better)'},
        },
        'rel': {
            'mega_bytes_per_second': {'ylabel': '× yamlcpp', 'title': 'speed\nMB/s as multiple of yamlcpp (more is better)'},
            'cpu_time_ms': {'ylabel': '× yamlcpp', 'title': 'CPU time\nCPU time as multiple of yamlcpp (less is better)'},
        },
    }
    filterout_names = [
        "mid-config", # fyaml has crazy outlier results, 26828695.22x yamlcpp!
    ]
    for propname, propresults in values[action].items():
        table = prettytable.PrettyTable(title=f"{action} {varspecs['vals'][propname]['title']}: all files")
        if ("bm_" + runname) not in values[action][propname]:
            continue
        runname = names[f'ryml.{variant}']
        reffiles = values[action][propname]["bm_" + runname]['files']
        refsizes = values[action][propname]["bm_" + runname]['sizes']
        filterout_indices = [reffiles.index(fname) for fname in filterout_names if fname in reffiles]
        filterout_indices = sorted(filterout_indices, reverse=True)
        filterout_ = lambda li: filterout(li, filterout_indices)
        reffiles = filterout_(reffiles)
        refsizes = filterout_(refsizes)
        table.add_column("file", reffiles, align="l")
        table.add_column("size (KB)", [f"{sz / 1000:.1f}" for sz in refsizes], align="r")
        for var in ('vals', 'rel'):
            for libname, runname in names.items():
                result = values[action][propname]["bm_" + runname]
                files = filterout_(result['files'])
                sizes = filterout_(result['sizes'])
                if files != reffiles or sizes != refsizes:
                    raise Exception("files not matching")
                propdata = panel.first_run.property_plot_data(propname)
                propdata.human_name_short = f"{libname}(x)" if var == 'rel' else libname
                rvar = filterout_(result[var])
                add_cols(table, propdata, rvar)
        tablename = f"{dir_}/ryml-bm-{action}.{variant}-scatter-{propname}.txt"
        with open(tablename, "w") as tablefile:
            print(tablename)
            print(table)
            print(table, file=tablefile)
        for var in ('vals', 'rel'):
            fig, ax = plt.subplots()
            vspecs = varspecs[var][propname]
            for libname, runname in names.items():
                results = propresults["bm_" + runname]
                x = [r / 1000 for r in filterout_(results['sizes'])]
                y = filterout_(results[var])
                ax.scatter(x, y, label=libname)
            ax.set(title=f"{title}: {vspecs['title']}")
            ax.set_xscale('log')
            if vspecs.get('ylog'):
                ax.set_yscale('log')
            ax.set_xlabel('file size, KB')
            ax.set_ylabel(vspecs['ylabel'])
            ax.legend()
            ax.grid(True)
            if _dbg:
                plt.show()
            plotname = f"{dir_}/ryml-bm-{action}.{variant}-scatter-{propname}-{var}.png"
            print(plotname)
            plt.savefig(plotname, bbox_inches='tight', dpi=100)
            plt.clf()


def plot_scatter(dir_: str, name_: str):
    if name_ == "emit":
        plot_scatter_action(dir_, "emit", "tree")
        plot_scatter_action(dir_, "emit", "ievt")
    elif name_ == "parse":
        plot_scatter_action(dir_, "parse", "tree")
        plot_scatter_action(dir_, "parse", "ievt.resize")
        plot_scatter_action(dir_, "parse", "ievt.noresize")
    else:
        raise Exception(f"unknown name: {name}")


def add_to_scatter(dir_: str, action: str, filename: str, filepath: str, json_files):
    datafile = f"{dir_}/ryml-bm-{action}-scatter-_specs.yml"
    data = []
    if os.path.exists(datafile):
        with FileLock(f"{datafile}.lock") as lock:
            with open(datafile) as filein:
                data = yaml.load(filein, Loader=Loader)
        if data is None:
            data = []
    json_files = sorted(json_files)
    for entry in data:
        if entry['json'] == json_files:
            assert entry['name'] == filename
            assert entry['path'] == filepath
            return
    data.append({
        'name': filename,
        'path': filepath,
        'size': os.path.getsize(filepath),
        'json': json_files,
    })
    data.sort(key=lambda x: x['path'])
    with FileLock(f"{datafile}.lock") as lock:
        with open(datafile, "w") as fileout:
            yaml.dump(data, fileout, Dumper=Dumper)


# -----------------------------------------------------------------------------

def _compare_commits__find_build_dir(cwd: str, compiler: str, variant: str):
    scatter_file = None
    builddir = None
    name = f'{cwd}/build/*-{compiler_names[compiler]}*-{variant}'
    builddirs = glob.glob(name)
    if len(builddirs) == 0:
        print(f"no build dir found: {name}")
        return None
    print(f"existing build dirs: {builddirs}")
    if len(builddirs) > 1:
        raise Exception(f"too many build dirs: {builddirs}")
    builddir = builddirs[0]
    print(f"found build dir: {builddir}")
    return builddir


def _compare_commits__find_scatter_file(action: str, cwd: str, compiler: str, variant: str):
    scatter_file = None
    builddir = _compare_commits__find_build_dir(cwd, compiler, variant)
    if builddir is None:
        return None
    globpat = f'{builddir}/bm/bm-results/ryml-bm-{action}-scatter-mega_bytes*-data.yml'
    results = glob.glob(globpat)
    print(f"{os.path.basename(builddir)}: glob={globpat}")
    print(f"{os.path.basename(builddir)}: existing results: {results}")
    if len(results) > 0:
        if len(results) > 1:
            raise Exception(f"too many build result files: {results}")
        scatter_file = results[0]
        print(f"{os.path.basename(builddir)}: found scatter results: {scatter_file}")
    else:
        print(f"{os.path.basename(builddir)}: no scatter results found!")
    return scatter_file


def _compare_commits__run_one_maybe_(action: str, commit: dict, compiler: str, steps: list, bmfilter: str):
    cwd = os.path.dirname(os.path.dirname(__file__))
    variant = 'bmcmp_' + commit['id']
    scatter_file = _compare_commits__find_scatter_file(
        action=action,
        cwd=cwd,
        compiler=compiler,
        variant=variant)
    if scatter_file is not None:
        print(f"{commit['id']}: found scatter file={scatter_file}")
    else:
        print(f"{commit['id']}: scatter file not found! running now.")
        for step in steps:
            print("--" * 40)
            cmd_ = step.format(id=variant,
                              commit=commit['commit'],
                              compiler=compiler,
                              action=action,
                              filter=bmfilter)
            print(cmd_)
            scmd = shlex.split(cmd_)
            print(scmd)
            subprocess.run(scmd, cwd=cwd).check_returncode()
        scatter_file = _compare_commits__find_scatter_file(
            action=action,
            cwd=cwd,
            compiler=compiler,
            variant=variant)
        print(f"{commit['id']}: found scatter file={scatter_file}")
        assert scatter_file is not None
    return scatter_file


def _compare_commits__run_all_maybe_(action: str, commits: list, compiler: str, steps: list, bmfilter: str):
    commit_scatter_files = []
    for commit in commits:
        print(f"running:\n    commit: {commit}\n    bms={bmfilter}")
        filename = _compare_commits__run_one_maybe_(
            action=action,
            commit=commit,
            compiler=compiler,
            steps=steps,
            bmfilter=bmfilter)
        commit_scatter_files.append(filename)
    return commit_scatter_files


def _compare_commits__gather_filelist_(commit_scatter_files):
    all_files = {}
    for filename in commit_scatter_files:
        with open(filename) as filein:
            data = yaml.load(filein, Loader=Loader)
        for bm, bm_results in data.items():
            assert len(bm_results['files']) == len(bm_results['sizes'])
            for f, sz in zip(bm_results['files'], bm_results['sizes']):
                if f in all_files.keys():
                    assert all_files[f] == sz
                else:
                    all_files[f] = sz
    all_files = pd.DataFrame({
        "files": all_files.keys(),
        "sizes": all_files.values(),
    })
    all_files.set_index("files", inplace=True)
    print(all_files)
    return all_files


def _compare_commits__gather_incremental_results(commit_scatter_files: list,
                                                 commits: list,
                                                 benchmarks: list,
                                                 all_files: pd.DataFrame):
    commit_results = []
    for commit_scatter_file, commit in zip(commit_scatter_files, commits):
        with open(commit_scatter_file) as filein:
            commit_scatter_data = yaml.load(filein, Loader=Loader)
        selected = {}
        for bm in benchmarks:
            bm_results = commit_scatter_data.get(bm, None)
            if bm_results is None:
                print(f"commit {commit['id']}: bm not found: {bm}")
                print(f"    scatterfile={commit_scatter_file}")
                print(f"    names={commit_scatter_data.keys()}")
                continue
                #raise Exception(f"commit {commit['id']}: bm {bm} not found in scatter file: {commit_scatter_file}")
            print("commit:", commit['id'], " add bm:", bm)
            df = pd.DataFrame({
                'files': np.array(bm_results['files']),
                'vals': np.array(bm_results['vals']),
            })
            # https://pandas.pydata.org/docs/reference/api/pandas.DataFrame.join.html
            selected[bm] = all_files.join(df.set_index("files"))
            #print(f"selected:\n{selected[bm]}")
        commit_results.append(selected)
    assert len(commit_results) > 0
    # compute the incremental and cumulative changes
    def pc_improv(base: np.array, now: np.array):
        return 100.0 * (now / base - 1.0)
    for i, curr in enumerate(commit_results):
        if i == 0:
            first = curr
            prev = curr
        else:
            for bm, bm_results in curr.items():
                bm_results['from_base'] = pc_improv(first[bm]['vals'], bm_results['vals'])
                if len(commit_results) > 2:
                    bm_results['from_prev'] = pc_improv(prev[bm]['vals'], bm_results['vals'])
            #print(i, specs['commits'][i], bm, bm_results)
            #print("keys", bm_results.keys())
        prev = curr
    return commit_results


def _compare_commits__mk_table_incremental(table_style, commits, commit_results, bm, filenames):
    table = prettytable.PrettyTable()
    table.title = f"{bm}\nchanges in throughput, MB/s"
    table.add_column("file", filenames, align="l")
    #table.add_column("KB", [f"{sz / 1000.0:.1f}" for sz in bm_results["sizes"]], align="r")
    colnames = [c['id'] for c in commits]
    # baseline column
    cr = commit_results[0][bm]
    table.add_column(colnames[0], [f"{v:.1f}" for v in cr['vals']], align="r")
    # first improv column
    cr = commit_results[1][bm]
    table.add_column(colnames[1], [
        f"{val:.1f}{table_style.BREAK}{_improvpc(from_base, table_style)}"
        for val, from_base
        in zip(cr['vals'], cr['from_base'])
    ])
    # subsequent improv column
    for i in range(2, len(colnames)):
        cr = commit_results[i][bm]
        table.add_column(colnames[i], [
            f"{val:.1f}{table_style.BREAK}{_improvpc(from_prev, table_style)} → {_improvpc(from_base, table_style)}"
            for (val, from_prev, from_base)
            in zip(cr['vals'], cr['from_prev'], cr['from_base'])
        ])
    return table


def _compare_commits__mk_table_all_benchmarks(table_style,
                                              base_name: str, curr_name: str,
                                              base, curr,
                                              bms, filenames):
    table = prettytable.PrettyTable()
    table.title = f"{base_name} → {curr_name}\nchanges in throughput, MB/s"
    table.add_column("file", filenames, align="l")
    for bm in bms:
        name = bm.replace("bm_", "")
        table.add_column(name, [
            f"{baseval:.1f} → {currval:.1f}{table_style.BREAK}{_improvpc(currimprov, table_style)}"
            for baseval, currval, currimprov
            in zip(base[bm]['vals'], curr[bm]['vals'], curr[bm]['from_base'])
        ])
    return table


def _improvpc(percentage, table_style, zero_window=5.0):
    if percentage > zero_window:
        return f"{table_style.GREEN}{percentage:+.1f}%{table_style.NONE}"
    elif percentage < -zero_window:
        return f"{table_style.RED}{percentage:+.1f}%{table_style.NONE}"
    else:
        return f"{percentage:+.1f}%"


def _mk_table_and_save_formats(mktable_fn, save_fn):
    def get_markdown(t):
        t.set_style(prettytable.TableStyle.MARKDOWN)
        return t.get_string()
    first = False
    for ext, sty, getstr in (
        # leave colored text table in first place
        ('colors.txt'  , TableStyleTerm , lambda t: table.get_string()),
        ('nocolors.txt', TableStylePlain, lambda t: table.get_string()),
        ('colors.md'   , TableStyleGFM  , get_markdown),
        ('nocolors.md' , TableStylePlain, get_markdown),
        ('html'        , TableStyleHtml , lambda t: t.get_html_string(escape_header=False, escape_data=False)),
    ):
        table = mktable_fn(sty)
        if not first:
            print(table)
            first = True
        save_fn(getstr(table), ext)


class TableStyleTerm:
    RED = "\033[0;31;40m"
    GREEN = "\033[0;32;40m"
    BLUE = "\033[0;34;40m"
    NONE = "\033[0m"
    BREAK = "\n"
class TableStyleHtml:
    RED = "<span style=\"color:red\">"
    GREEN = "<span style=\"color:green\">"
    BLUE = "<span style=\"color:blue\">"
    NONE = "</span>"
    BREAK = "<br>"
class TableStyleGFM: # for pasting table in github. <span> or <font> don't work!
    RED = "$\\color{red}{\\text{"
    GREEN = "$\\color{green}{\\text{"
    BLUE = "$\\color{blue}{\\text{"
    NONE = "}}$"
    BREAK = "<br>"
class TableStylePlain:
    RED = ""
    GREEN = ""
    BLUE = ""
    NONE = ""
    BREAK = "\n"


def compare_commits_from_yaml_specs(specs_filename: str, action: str, compiler: str):
    with open(specs_filename) as filein:
        specs = yaml.load(filein, Loader=Loader)
    cwd = os.path.dirname(os.path.dirname(__file__))
    benchmarks = set() # list later
    for _, v in rymlbmname.items():
        print(v)
        if action in v.keys():
            bm = v[action]
            benchmarks.add(bm)
            if action == "emit":
                if "tree" in bm:
                    benchmarks.add(bm.replace("tree", "tree_nosty"))
                elif "ievt" in bm:
                    benchmarks.add(bm.replace("ievt", "ievt_nosty"))
                benchmarks.add("yamlcpp")
    benchmarks = list(sorted(benchmarks))
    bmfilter = "|".join(benchmarks)
    benchmarks = ["bm_" + bm for bm in benchmarks]
    commits = specs['commits']
    #
    # build and run as needed
    #
    commit_scatter_files = _compare_commits__run_all_maybe_(
        action=action,
        commits=commits,
        compiler=compiler,
        steps=specs['steps'],
        bmfilter=bmfilter)
    # not all benchmarks have the same input file set. So we need to
    # gather a list of all the input files.
    benchmarked_files = _compare_commits__gather_filelist_(commit_scatter_files)
    # gather the incremental results, containing the incremental
    # and cumulative changes across commits:
    commit_results = _compare_commits__gather_incremental_results(
        commit_scatter_files=commit_scatter_files,
        commits=commits,
        benchmarks=benchmarks,
        all_files=benchmarked_files)
    # create one results table per benchmark, with each commit as a column
    for bm in benchmarks:
        print(bm)
        tablename = f'ryml-bm-{action}-improvtable-{bm}-all_commits'
        # function to create the table
        mktable = lambda style: _compare_commits__mk_table_incremental(
                table_style=style,
                commits=commits,
                commit_results=commit_results,
                bm=bm,
                filenames=benchmarked_files.index)
        # function to save the table in each build dir
        def savetable_allbuilds(tablestr, ext):
            for i in range(len(commits)):
                savedir = os.path.dirname(commit_scatter_files[i])
                filename = f"{savedir}/{tablename}.{ext}"
                print("saving", filename)
                with open(filename, "w", encoding="utf-8") as file:
                    file.write(tablestr)
        # save the table
        _mk_table_and_save_formats(mktable, savetable_allbuilds)
    # create one overall table per improv commit, with each benchmark
    # as a column
    for i in range(1, len(commits)):
        commit = commits[i]
        results = commit_results[i]
        print(commit['id'])
        # function to create the table
        mktable = lambda style: _compare_commits__mk_table_all_benchmarks(
            table_style=style,
            base_name=commits[0]['id'],
            curr_name=commit['id'],
            base=commit_results[0],
            curr=results,
            bms=benchmarks,
            filenames=benchmarked_files.index)
        # function to save the table in each build dir
        tablename = f'ryml-bm-{action}-improvtable-all_benchmarks-{commit["id"]}'
        def savetable(tablestr, ext):
            savedir = os.path.dirname(commit_scatter_files[i])
            filename = f"{savedir}/{tablename}.{ext}"
            print("saving", filename)
            with open(filename, "w", encoding="utf-8") as file:
                file.write(tablestr)
        # save the table
        _mk_table_and_save_formats(mktable, savetable)


# -----------------------------------------------------------------------------
# -----------------------------------------------------------------------------
# -----------------------------------------------------------------------------

if __name__ == '__main__':
    args = sys.argv[1:]
    if len(args) < 1:
        raise Exception(f"usage: {sys.executable} ...")
    cmd = args[0]
    print("command:", cmd)
    if cmd == "scatter":
        if len(args) < 3:
            raise Exception(f"usage: {sys.executable} scatter <resultdir>")
        dir_ = args[1]
        name_ = args[2]
        plot_scatter(dir_, name_)
        exit()
    elif cmd == "compare":
        if len(args) < 4:
            raise Exception(f"usage: {sys.executable} compare <cmp_specs.yml> <cmd> <compiler>")
        specs = args[1]
        action = args[2]
        compiler = args[3]
        compare_commits_from_yaml_specs(
            specs_filename=specs,
            action=action,
            compiler=compiler)
        exit()
    if len(args) < 3:
        raise Exception(f"usage: {sys.executable} {sys.argv[0]} <filename> <filepath> <jsonfile>")
    filename = args[1]
    filepath = args[2]
    json_files = args[3:]
    print("filename:", filename)
    print("filepath:", filepath)
    print("json_files:", json_files)
    dir_ = os.path.dirname(json_files[0])
    for jf in json_files:
        print("json_file:", jf, flush=True)
        assert os.path.dirname(jf) == dir_, (os.path.dirname(jf), dir_)
        assert os.path.exists(jf), jf
    add_to_scatter(dir_, cmd, filename, filepath, json_files)
    if cmd == "emit":
        plot_emit(dir_, filename, json_files)
    elif cmd == "parse":
        plot_parse(dir_, filename, json_files)
    else:
        raise Exception(f"not implemented: {cmd}")
