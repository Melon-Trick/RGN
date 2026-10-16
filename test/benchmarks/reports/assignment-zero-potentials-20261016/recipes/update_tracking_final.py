from pathlib import Path
import json

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
report = 'test/benchmarks/reports/assignment-zero-potentials-20261016/README.md'
assert json.loads((OUT / 'controlled-final/regression.json').read_text())['passed']
assert json.loads((OUT / 'non-cbs-benchmarks/regression.json').read_text())['passed']
assert not json.loads((OUT / 'matrix-comparison.json').read_text())['lost']
assert all(row['passed'] for row in json.loads((OUT / 'bounded-results.json').read_text()))

def write(name, text):
    (ROOT / name).write_text(text, encoding='utf-8', newline='\n')

state = ('Ground : cadence Studio et schémas conservés. Le kernel partagé omet les mises à jour de potentiel nulles '
         'pour la préférence libre CBS ; formations et traces historiques conservées. Sur la porte à seize, '
         'fenêtre/recherche5s explicites :25 806 504→23 881 944 unités (−7,46%),même plan/14 613 états/mémoire ; '
         'chrono de réservation1942,61→1924,99ms (gain observé modeste,non universel). '
         '216audits :40/54 sous fenêtre historique et42/54 sous5s,aucun succès perdu,82plans identiques hors temps/travail. '
         '77contrats dont13Studio/24scènes,Recast édité aller/retour,Java FFM/publication,21anciens contrats et comparatifs, '
         'huit catalogues bornés/192arrivées passent. Quatre profils avant et quatre après ; '
         'annulation/PMR et3072matrices sous GCC/Clang ASan/UBSan,lint strict ciblé passent. '
         'ABI1.126,défauts et quotas inchangés ; aucune qualification globale. '
         'Prochaine action : progression des foules réactives et capsules verticales sous leur contrat physique ; '
         'les grands refus Ground à seize restent ouverts. ')
for name in ('docs/HANDOFF.md', 'strat.md'):
    text = (ROOT / name).read_text(encoding='utf-8')
    prefix = '../' if name.startswith('docs/') else ''
    start = text.index('Ground : cadence Studio configurable')
    marker = '[Preuves et limites](' + prefix + 'test/benchmarks/reports/studio-reservation-timing-20261015/README.md).'
    end = text.index(marker, start) + len(marker)
    text = text[:start] + state + '[Quatre catégories et limites](' + prefix + report + ').' + text[end:]
    text = text.replace('Qualification automatisée Studio actuelle :110/110',
                        'Qualification de tous les tests Studio du15octobre :110/110', 1)
    text = text.replace('Les benchmarks et profils natifs restent les preuves datées du lot précédent, sans nouvelle mesure comparée dans ce lot Studio.',
                        'Ce passage complet précède le lot courant ciblé77/13Studio ; les nouvelles mesures natives sont détaillées ci-dessous.', 1)
    text = text.replace('**15 octobre 2026**', '**16 octobre 2026**', 1)
    text = text.replace('Point de reprise PLAN-001 au 15 octobre', 'Point de reprise PLAN-001 au 16 octobre', 1)
    write(name, text)

text = (ROOT / 'remaining.md').read_text(encoding='utf-8')
start = text.index('- [ ] Profiler les refus Ground à seize')
end = text.index('- [ ] Réduire les arrêts de réorganisation', start)
text = text[:start] + (
    '- [x] Profiler les refus Ground à seize et retirer le travail nul des potentiels\n'
    '  dans le kernel partagé, sans nouveau stockage ni changement de départage.\n'
    '  3072matrices/oracle,3840traces historiques,GCC/Clang ASan/UBSan ;\n'
    '  77contrats dont13Studio,Recast/Java,21anciens contrats et comparatifs,\n'
    '  192arrivées bornées.216audits,aucun succès perdu ;porte à seize sous5s :\n'
    '  travail−7,46%,plan/états/mémoire identiques,chrono observé−0,91%.\n'
    '  [Quatre catégories et profils](' + report + ').\n'
    '- [ ] Améliorer la progression des approches/attentes Ground, puis les capsules\n'
    '  verticales sous leur contrat physique. Fenêtre historique40/54 et choix5s42/54\n'
    '  rejoués par rôle ;les refus à seize ne sont pas résolus par cette optimisation.\n'
    '  Les neuf blocages locaux des matrices18/27,six flux réactifs lents à quatre,\n'
    '  variantes sphériques29/36 et capsules9/18 restent ouverts :aucun nouveau\n'
    '  rejeu complet de ces anciennes campagnes. Boîtes/corps inclinés/mixtes et\n'
    '  physique hôte non qualifiés ;aucun défaut SDK ou quota relevé.\n'
    '  [Preuves actuelles](' + report + '), '
    '[limites physiques](test/benchmarks/reports/ground-intent-continuation-20261015/README.md).\n'
) + text[end:]
write('remaining.md', text.replace('**15 octobre 2026**', '**16 octobre 2026**', 1))

text = (ROOT / 'tickets.md').read_text(encoding='utf-8')
lines = text.splitlines()
for i, line in enumerate(lines):
    if line.startswith('| [PLAN-001]'):
        lines[i] = ('| [PLAN-001](debt.md#plan-001) | fonctionnalité | Partiel | '
                    'Potentiels nuls :travail−7,46%,mêmes plan/états/mémoire ;77contrats/13Studio,Recast/Java,21benchmarks contrôlés,192arrivées bornées | '
                    '216audits :40/54 et42/54 selon fenêtre,aucun succès perdu ;refus à seize persistants. '
                    'Poursuivre les foules réactives/capsules ;incrémental,formations,GPU partiels | '
                    '[Quatre catégories et limites](' + report + '), [périmètre CBS](docs/cbs_delivery_scope.md) |')
    elif line.startswith('| [ARCH-001]'):
        lines[i] = line.replace('| Partiel | ', '| Partiel | Affectation :protocole statique de travail séparé du départage,kernel unique et traces historiques conservées ; ', 1).replace('| [Placement sous contrat]', '| [Affectation et ressources](' + report + '), [Placement sous contrat]', 1)
    elif line.startswith('| [EDIT-001]'):
        lines[i] = line.replace('|110/110Studio enregistrés', '|Qualification complète du15octobre :110/110Studio enregistrés', 1)
write('tickets.md', '\n'.join(lines).replace('**15 octobre 2026**', '**16 octobre 2026**', 1) + '\n')

text = (ROOT / 'debt.md').read_text(encoding='utf-8')
lines = text.splitlines()
for i, line in enumerate(lines):
    if line.startswith('| Foules locales Ground |'):
        lines[i] = ('| Foules locales Ground | Kernel d’affectation partagé :travail−7,46% sur la porte à seize '
                    'sous fenêtre/recherche5s,même plan/états/mémoire ;77contrats/Java,21benchmarks et192arrivées bornées. '
                    '216audits :40/54 historique et42/54 sous5s,aucun succès perdu ;aucun nouveau cas résolu. '
                    'Réactif,capsules,corps inclinés/mixtes et refus à seize ouverts | [Quatre catégories et limites](' + report + ') |')
text = '\n'.join(lines) + '\n'
text = text.replace('Configuration Studio :adaptateur pur partagé',
                    'Affectation partagée :protocole de travail des potentiels distinct du départage, '
                    'kernel unique,annulation et PMR conservés ;formations historiques inchangées. '
                    '3072matrices et lint strict ciblé,77contrats et bindings passent ;audit transversal ouvert. '
                    '[Contrats et preuves](' + report + '). Configuration Studio :adaptateur pur partagé', 1)
write('debt.md', text.replace('**15 octobre 2026**', '**16 octobre 2026**', 1))

text = (ROOT / 'docs/frameworks.md').read_text(encoding='utf-8')
lines = text.splitlines()
for i, line in enumerate(lines):
    if line.startswith('| Affectation rectangulaire |'):
        lines[i] = line[:-2] + (' Protocole statique de travail indépendant du départage :'
            '`preserve` conserve les traces historiques ;`omitZero` garde un checkpoint par pas nul '
            'et retire uniquement les écritures sans effet. Préférence libre CBS optée à la composition,'
            'ordre ascendant inchangé ;workspace frais et finitude des pas non nuls sous contrat. '
            '[Régression et ressources](../' + report + ') |')
write('docs/frameworks.md', '\n'.join(lines) + '\n')
print('six current tracking documents updated', flush=True)
