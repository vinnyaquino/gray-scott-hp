# Gera os gráficos e as tabelas a partir dos CSVs. Usa a mediana das repetições, com 1 x 1 como base.
# Uso: python grafico.py > tabelas.md
import os
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import pandas as pd

CORES = {"mpi": "#1f77b4", "openmp": "#d62728", "hibrido": "#2ca02c"}
NOMES = {
    "mpi": "MPI puro (P x 1)",
    "openmp": "OpenMP puro (1 x T)",
    "hibrido": "Híbrido (até 16 threads/processo)",
}


def le(arquivo):
    if not os.path.exists(arquivo):
        return None
    df = pd.read_csv(arquivo, on_bad_lines="skip")
    df["nucleos"] = df["procs"] * df["threads"]
    df["config"] = df["procs"].astype(str) + "x" + df["threads"].astype(str)
    return df


def mediana(df):
    cols = ["t_total", "t_comp_max", "t_comp_min", "t_comm_max", "t_comm_med"]
    chaves = ["familia", "modo", "nx", "ny", "procs", "threads", "nucleos", "config"]
    return df.groupby(chaves, as_index=False)[cols].median()


def base_1x1(m, nx, ny):
    linha = m[(m.procs == 1) & (m.threads == 1) & (m.nx == nx) & (m.ny == ny) & (m.modo == 0)]
    return linha["t_total"].median()


def forte(m):
    tamanhos = sorted(m.nx.unique())
    fig_s, ax_s = plt.subplots(1, len(tamanhos), figsize=(5 * len(tamanhos), 4.5), squeeze=False)
    fig_e, ax_e = plt.subplots(1, len(tamanhos), figsize=(5 * len(tamanhos), 4.5), squeeze=False)

    print("\n## Escalabilidade forte (500 passos)\n")
    for k, n in enumerate(tamanhos):
        t1 = base_1x1(m, n, n)
        print(f"\n### Grade {n} x {n}  (T1 = {t1:.3f} s)\n")
        print("| Família | P x T | Núcleos | Tempo (s) | Speedup | Eficiência |")
        print("|---|---|---|---|---|---|")
        for fam in ["mpi", "openmp", "hibrido"]:
            d = m[(m.familia == fam) & (m.nx == n) & (m.modo == 0)].sort_values("nucleos")
            if d.empty:
                continue
            s = t1 / d.t_total
            e = s / d.nucleos
            ax_s[0, k].plot(d.nucleos, s, "o-", color=CORES[fam], label=NOMES[fam])
            ax_e[0, k].plot(d.nucleos, 100 * e, "o-", color=CORES[fam], label=NOMES[fam])
            for (_, r), sp, ef in zip(d.iterrows(), s, e):
                print(f"| {fam} | {r.config} | {r.nucleos} | {r.t_total:.4f} | {sp:.2f} | {100 * ef:.1f}% |")
        nuc = sorted(m.nucleos.unique())
        ax_s[0, k].plot(nuc, nuc, "k--", lw=1, label="Ideal")
        for ax, titulo in ((ax_s[0, k], "Speedup"), (ax_e[0, k], "Eficiência (%)")):
            ax.set_xscale("log", base=2)
            ax.set_xticks(nuc)
            ax.set_xticklabels(nuc)
            ax.set_xlabel("Núcleos (processos x threads)")
            ax.set_ylabel(titulo)
            ax.set_title(f"{n} x {n}")
            ax.grid(alpha=0.3)
        ax_s[0, k].set_yscale("log", base=2)
        ax_e[0, k].set_ylim(0, 110)
    ax_s[0, 0].legend(fontsize=8)
    ax_e[0, 0].legend(fontsize=8)
    fig_s.suptitle("Escalabilidade forte - speedup (base: 1 processo x 1 thread)")
    fig_e.suptitle("Escalabilidade forte - eficiência")
    fig_s.tight_layout()
    fig_e.tight_layout()
    fig_s.savefig("fig_forte_speedup.png", dpi=150)
    fig_e.savefig("fig_forte_eficiencia.png", dpi=150)
    print("\nGerados: fig_forte_speedup.png, fig_forte_eficiencia.png")


def barras_combo(m, fam_bloq, fam_sobrep, titulo, arquivo):
    # Cada barra mostra a comunicação embaixo e o cálculo em cima, lado a lado para os dois modos.
    d0 = m[m.familia == fam_bloq]
    if d0.empty:
        return
    tamanhos = sorted(d0.nx.unique())
    fig, axs = plt.subplots(1, len(tamanhos), figsize=(6 * len(tamanhos), 4.8), squeeze=False)
    print(f"\n## {titulo}\n")
    print("| Grade | Modo | P x T | Tempo (s) | Comunicação máx (s) | % comunicação | Desequilíbrio cálculo (máx/mín) |")
    print("|---|---|---|---|---|---|---|")
    for k, n in enumerate(tamanhos):
        ax = axs[0, k]
        largura = 0.4
        for desloc, fam, nome, hach in ((-0.2, fam_bloq, "bloqueante", ""), (0.2, fam_sobrep, "sobreposto", "//")):
            d = m[(m.familia == fam) & (m.nx == n)].sort_values("procs")
            if d.empty:
                continue
            x = range(len(d))
            calc = d.t_total - d.t_comm_max
            ax.bar([i + desloc for i in x], d.t_comm_max, largura, color="#ff7f0e", hatch=hach,
                   edgecolor="k", lw=0.5, label=f"comunicação ({nome})")
            ax.bar([i + desloc for i in x], calc, largura, bottom=d.t_comm_max, color="#1f77b4",
                   hatch=hach, edgecolor="k", lw=0.5, label=f"cálculo ({nome})")
            ax.set_xticks(list(x))
            ax.set_xticklabels(d.config, rotation=45)
            for _, r in d.iterrows():
                print(f"| {n} | {nome} | {r.config} | {r.t_total:.4f} | {r.t_comm_max:.4f} | "
                      f"{100 * r.t_comm_max / r.t_total:.1f}% | {r.t_comp_max / r.t_comp_min:.3f} |")
        ax.set_title(f"{n} x {n}")
        ax.set_xlabel("Processos x threads")
        ax.set_ylabel("Tempo (s)")
        ax.grid(axis="y", alpha=0.3)
    axs[0, 0].legend(fontsize=7)
    fig.suptitle(titulo)
    fig.tight_layout()
    fig.savefig(arquivo, dpi=150)
    print(f"\nGerado: {arquivo}")


def fraca(m, m2):
    print("\n## Escalabilidade fraca (2048 colunas x 256 linhas por núcleo, 500 passos)\n")
    print("| Família | P x T | Núcleos | Grade | Tempo (s) | Eficiência T1/Tp |")
    print("|---|---|---|---|---|---|")
    fig, ax = plt.subplots(figsize=(7, 4.5))
    t1 = base_1x1(m, 2048, 256)
    for fam in ["mpi", "openmp", "hibrido"]:
        d = m[m.familia == fam].sort_values("nucleos")
        if m2 is not None:
            d = pd.concat([d, m2[m2.familia == fam]]).sort_values("nucleos")
        if d.empty:
            continue
        e = t1 / d.t_total
        ax.plot(d.nucleos, 100 * e, "o-", color=CORES[fam], label=NOMES[fam])
        for (_, r), ef in zip(d.iterrows(), e):
            print(f"| {fam} | {r.config} | {r.nucleos} | {r.nx}x{r.ny} | {r.t_total:.4f} | {100 * ef:.1f}% |")
    ax.axhline(100, color="k", ls="--", lw=1, label="Ideal")
    if m2 is not None:
        ax.axvline(128, color="gray", ls=":", lw=1)
        ax.text(132, 5, "2 nós", color="gray")
    nuc = sorted(set(m.nucleos) | (set(m2.nucleos) if m2 is not None else set()))
    ax.set_xscale("log", base=2)
    ax.set_xticks(nuc)
    ax.set_xticklabels(nuc)
    ax.set_ylim(0, 110)
    ax.set_xlabel("Núcleos (processos x threads)")
    ax.set_ylabel("Eficiência (%)")
    ax.set_title("Escalabilidade fraca")
    ax.grid(alpha=0.3)
    ax.legend(fontsize=8)
    fig.tight_layout()
    fig.savefig("fig_fraca.png", dpi=150)
    print("\nGerado: fig_fraca.png")


def melhores(m):
    print("\n## Melhor configuração por grade\n")
    print("| Grade | Núcleos | Família | P x T | Modo | Tempo (s) |")
    print("|---|---|---|---|---|---|")
    for n in sorted(m.nx.unique()):
        d = m[(m.nx == n) & (m.ny == n)]
        for nuc in sorted(d.nucleos.unique()):
            if nuc < 128:
                continue
            r = d[d.nucleos == nuc].sort_values("t_total").iloc[0]
            print(f"| {n} | {nuc} | {r.familia} | {r.config} | {r.modo} | {r.t_total:.4f} |")


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    f = le("resultados_forte.csv")
    w = le("resultados_fraca.csv")
    f2 = le("resultados_2nos.csv")
    w2 = le("resultados_fraca_2nos.csv")
    if f is None and f2 is None:
        print("Nenhum CSV encontrado nesta pasta.")
        return
    mf = mediana(f) if f is not None else None
    if mf is not None:
        forte(mf)
        barras_combo(mf, "combo128", "combo128_sobrep",
                     "128 núcleos (1 nó) divididos em processos x threads", "fig_combo128.png")
    if w is not None:
        fraca(mediana(w), mediana(w2) if w2 is not None else None)
    if f2 is not None:
        m2 = mediana(f2)
        barras_combo(m2, "1no", "1no_sobrep", "128 núcleos em 1 nó", "fig_1no_grandes.png")
        barras_combo(m2, "2nos", "2nos_sobrep", "256 núcleos em 2 nós", "fig_2nos.png")
        melhores(m2)
    elif mf is not None:
        melhores(mf)


if __name__ == "__main__":
    main()
