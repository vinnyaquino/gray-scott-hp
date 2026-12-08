"""Gera os gráficos da análise a partir dos CSVs do repositório."""

import csv
from collections import defaultdict
from pathlib import Path
from statistics import median

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


SEQUENCIAL = Path(__file__).resolve().parent.parent
RESULTADOS = SEQUENCIAL / "resultados"
MPI = SEQUENCIAL.parent / "mpi-openmp"
GRAFICOS = RESULTADOS / "graficos"
GRADES = (512, 1024, 2048)
NUCLEOS = (1, 2, 4, 8, 16, 32, 64, 128)
CORES = ("#305F83", "#A75019", "#007865")


def linhas_csv(path):
    with path.open(newline="", encoding="utf-8") as arquivo:
        return list(csv.DictReader(arquivo))


def medianas_por_chave(amostras):
    tempos = defaultdict(dict)
    for chave, repeticao, tempo in amostras:
        if repeticao in tempos[chave] or not 0 < tempo < float("inf"):
            raise ValueError(f"Amostra inválida ou duplicada: {chave}, {repeticao}")
        tempos[chave][repeticao] = tempo
    for chave, repeticoes in tempos.items():
        if set(repeticoes) != set(range(1, 6)):
            raise ValueError(f"Esperadas cinco repetições para {chave}")
    return {chave: median(repeticoes.values()) for chave, repeticoes in tempos.items()}


def serie_mpi(linhas):
    return medianas_por_chave(
        ((int(l["nx"]), int(l["ny"]), int(l["procs"]) * int(l["threads"])),
         int(l["rep"]), float(l["t_total"]))
        for l in linhas if l["familia"] == "hibrido" and l["modo"] == "0" and l["passos"] == "500"
    )


def salvar(fig, nome):
    fig.savefig(GRAFICOS / f"{nome}.png", dpi=180, facecolor="white")
    plt.close(fig)


def grafico_tempos(forte, gpu):
    seq = medianas_por_chave(
        (int(l["size"]), int(l["trial"]), float(l["seconds"]))
        for l in linhas_csv(RESULTADOS / "amostras.csv")
        if l["job_id"] == "2317334" and l["steps"] == "500" and l["validated"] == "True"
    )
    fig, ax = plt.subplots(figsize=(9, 5), layout="constrained")
    series = (
        ("Sequencial · Xeon, 1 núcleo", [1000 * seq[n] for n in GRADES], "#4B5563", "o"),
        ("MPI+OpenMP · AMD, 8 × 16", [1000 * forte[n, n, 128] for n in GRADES], CORES[0], "s"),
        ("OpenMP GPU otimizada · H200", [gpu['openmp', n, 'otimizada'] for n in GRADES], CORES[1], "D"),
        ("CUDA otimizada · H200", [gpu['cuda', n, 'otimizada'] for n in GRADES], CORES[2], "^"),
    )
    for nome, tempos, cor, marcador in series:
        ax.plot(range(len(GRADES)), tempos, label=nome, color=cor, marker=marcador, linewidth=2)
    ax.set(yscale="log", ylabel="Tempo mediano (ms, escala log)", xlabel="Grade",
           title="Tempo observado nas quatro implementações · 500 passos")
    ax.set_xticks(range(len(GRADES)), [f"{n}²" for n in GRADES])
    ax.grid(axis="y", alpha=.25)
    ax.legend(loc="center right", bbox_to_anchor=(.98, .60), frameon=False)
    salvar(fig, "tempos-quatro-versoes")


def grafico_escalabilidade(forte, fraca):
    fig, (sp, ef, weak) = plt.subplots(1, 3, figsize=(13.5, 4.6), layout="constrained")
    for grade, cor in zip(GRADES, CORES):
        ganho = [forte[grade, grade, 1] / forte[grade, grade, p] for p in NUCLEOS]
        sp.plot(NUCLEOS, ganho, "o-", label=f"{grade}²", color=cor)
        ef.plot(NUCLEOS, [100 * s / p for s, p in zip(ganho, NUCLEOS)], "o-", color=cor)
    sp.plot(NUCLEOS, NUCLEOS, ls="--", color="#77818C", label="Ideal")
    sp.set(title="Forte · speedup", ylabel="T₁ / Tₚ (×)", yscale="log")
    sp.legend(frameon=False)
    ef.set(title="Forte · eficiência", ylabel="(T₁ / Tₚ) / p (%)", ylim=(0, 117))
    recursos = (*NUCLEOS, 256)
    ref = fraca[2048, 256, 1]
    eficiencia = [100 * ref / fraca[2048, 256 * p, p] for p in recursos]
    weak.plot(recursos, eficiencia, "o-", color=CORES[0], label="Medições")
    weak.scatter(256, eficiencia[-1], color=CORES[1], zorder=3, label="2 nós")
    weak.set(title="Fraca · eficiência", ylabel="T₁ / Tₚ (%)", ylim=(0, 117))
    weak.legend(loc="lower left", frameon=False)
    for ax in (sp, ef, weak):
        ticks = recursos if ax is weak else NUCLEOS
        ax.set_xscale("log", base=2)
        ax.set_xticks(ticks, [str(p) for p in ticks])
        ax.set_xlabel("Núcleos (processos × threads)")
        ax.grid(alpha=.23)
    for ax in (ef, weak):
        ax.axhline(100, ls="--", color="#77818C", linewidth=1)
    fig.suptitle("Escalabilidade MPI+OpenMP · referência 1 processo × 1 thread por campanha", fontsize=14)
    salvar(fig, "escalabilidade-mpi-openmp")


def grafico_gpu(gpu):
    fig, ax = plt.subplots(figsize=(9, 5), layout="constrained")
    for chave, titulo, cor, marcador in (
        (("openmp", "base"), "OpenMP GPU base", CORES[1], "s"),
        (("openmp", "otimizada"), "OpenMP GPU otimizada", CORES[1], "D"),
        (("cuda", "base"), "CUDA base", CORES[2], "s"),
        (("cuda", "otimizada"), "CUDA otimizada", CORES[2], "D"),
    ):
        impl, versao = chave
        ax.plot(range(len(GRADES)), [gpu[impl, n, versao] for n in GRADES], label=titulo,
                color=cor, marker=marcador, linestyle="--" if versao == "base" else "-", linewidth=2)
    ax.set(yscale="log", ylabel="Tempo total mediano (ms, escala log)", xlabel="Grade",
           title="CUDA e OpenMP GPU na mesma NVIDIA H200 · job 2322660")
    ax.set_xticks(range(len(GRADES)), [f"{n}²" for n in GRADES])
    ax.grid(axis="y", alpha=.25)
    ax.legend(loc="upper left", frameon=False)
    salvar(fig, "cuda-openmp-h200")


def main():
    GRAFICOS.mkdir(exist_ok=True)
    forte = serie_mpi(linhas_csv(MPI / "resultados_forte.csv"))
    fraca = serie_mpi(linhas_csv(MPI / "resultados_fraca.csv") + linhas_csv(MPI / "resultados_fraca_2nos.csv"))
    gpu = medianas_por_chave(
        ((l["implementacao"], int(l["N"]), l["versao"]), int(l["repeticao"]), float(l["total_ms"]))
        for l in linhas_csv(RESULTADOS / "comparativo-h200" / "amostras.csv")
    )
    grafico_tempos(forte, gpu)
    grafico_escalabilidade(forte, fraca)
    grafico_gpu(gpu)


if __name__ == "__main__":
    main()
