"""Render measured greedy-fold counterexamples and private native selection counts."""
import argparse
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


def render(output):
    figure, axes = plt.subplots(1, 3, figsize=(12, 4), layout="constrained")
    axes[0].bar(["Paires", "Triangle", "Optimum"], [18, 9, 18],
                color=["#25835b", "#b84646", "#555555"])
    axes[0].set(title="Même problème · quantum 1", ylabel="Borne entière globale", ylim=(0, 20))
    axes[1].bar(["Pertes", "Gains", "Égalités"], [36, 60, 48],
                color=["#b84646", "#25835b", "#777777"])
    axes[1].set(title="24 ordres × 6 échelles", ylabel="Cas", ylim=(0, 70))
    x = [0, 1]
    axes[2].bar([v-.18 for v in x], [33, 46], .36, label="Historique en mots", color="#376a9b")
    axes[2].bar([v+.18 for v in x], [70, 56], .36, label="Cache positif privé", color="#cb8a36")
    axes[2].set(title="Studio · triangles sélectionnés", ylabel="Groupes",
                xticks=x, xticklabels=["12 aller", "24 aller transformé"], ylim=(0, 80))
    axes[2].legend(fontsize=8)
    for axis in axes:
        axis.grid(axis="y", alpha=.2)
        axis.set_axisbelow(True)
    figure.suptitle("Un gain local peut diminuer la borne globale", fontsize=15)
    figure.text(.5, -.035, "Rouge : perte · vert : gain · gris : référence/égalité. "
                "Comptages natifs exacts ; causalité et vitesse non établies.", ha="center", fontsize=9)
    figure.savefig(output, dpi=160, bbox_inches="tight")
    plt.close(figure)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output")
    render(parser.parse_args().output)
