# RGN

RGN est un noyau de navigation, de mouvement physique et de missions pour applications hôtes. Il relie géométrie, recherche, lissage, steering, évitement local, coordination et exécution observée. Le moteur hôte décrit les corps, les actions disponibles et la physique. Il reste responsable de l'application des commandes.

| Je développe en… | Guide utilisateur | Premier programme |
| --- | --- | --- |
| C++20 | [Documentation C++](docs/cpp/README.md) | [Construire et planifier](docs/cpp/demarrage/README.md) |
| Java 25 | [Documentation Java](docs/java/README.md) | [Installer et ouvrir un plan Ground](docs/java/demarrage/README.md) |

Un bon point de départ est un profil, un corps simple et un plan validé. Ajoutez ensuite le suivi observé, les changements de monde, puis la coordination ou les missions selon le besoin. Les guides proposent les deux parcours avec les mêmes notions et des exemples propres à chaque langage.

## Développement

- [Règles du dépôt](AGENTS.md), [exigences](cahier_des_charges.md) et [travail restant](remaining.md)
- [Tests et qualification](tools/test/DEVELOPMENT.md) et [profilage](tools/profiling/README.md)
- [Licences et provenance](third_party.md)
