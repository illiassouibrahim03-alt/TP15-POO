#include <cstddef>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct Saisie {
    std::string matricule;
    double note;
};

// Erreur locale, fréquente et attendue : optional, pas d'exception
[[nodiscard]] std::optional<Saisie> analyserLigne(std::string_view ligne) {
    const std::size_t p1 = ligne.find(';');
    if (p1 == std::string_view::npos) return std::nullopt;
    const std::size_t p2 = ligne.find(';', p1 + 1);
    if (p2 != std::string_view::npos) return std::nullopt; // 3 champs

    std::string matricule{ligne.substr(0, p1)};
    std::string texteNote{ligne.substr(p1 + 1)};
    if (matricule.empty() || texteNote.empty()) return std::nullopt;

    // Note sur 20, point ou virgule, deux décimales max
    for (char& c : texteNote) {
        if (c == ',') c = '.';
    }
    try {
        std::size_t lus = 0;
        const double note = std::stod(texteNote, &lus);
        if (lus != texteNote.size()) return std::nullopt;
        const std::size_t point = texteNote.find('.');
        if (point != std::string::npos && texteNote.size() - point - 1 > 2) {
            return std::nullopt;
        }
        if (note < 0.0 || note > 20.0) return std::nullopt;
        return Saisie{std::move(matricule), note};
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

// Erreur globale : exception personnalisée qui transporte toutes les erreurs
class ImportInvalide : public std::runtime_error {
public:
    explicit ImportInvalide(std::vector<std::string> erreurs)
        : std::runtime_error("import refuse"), erreurs_(std::move(erreurs)) {}

    [[nodiscard]] const std::vector<std::string>& erreurs() const noexcept {
        return erreurs_;
    }
private:
    std::vector<std::string> erreurs_;
};

class Carnet {
public:
    // Garantie forte : tout ou rien
    void importer(const std::vector<std::string>& lignes) {
        std::vector<std::string> erreurs;
        std::vector<Saisie> nouvelles;
        nouvelles.reserve(lignes.size());

        for (std::size_t i = 0; i < lignes.size(); ++i) {
            if (auto saisie = analyserLigne(lignes[i])) {
                nouvelles.push_back(std::move(*saisie));
            } else {
                erreurs.push_back("ligne " + std::to_string(i + 1) +
                                  " : " + lignes[i]);
            }
        }
        if (!erreurs.empty()) {
            throw ImportInvalide(std::move(erreurs));
        }

        // Préparer le nouvel état, puis valider par une opération noexcept
        std::vector<Saisie> resultat = saisies_;
        resultat.insert(resultat.end(),
                        std::make_move_iterator(nouvelles.begin()),
                        std::make_move_iterator(nouvelles.end()));
        saisies_.swap(resultat);
    }

    [[nodiscard]] std::size_t taille() const noexcept { return saisies_.size(); }
private:
    std::vector<Saisie> saisies_;
};

int main() {
    Carnet carnet;

    const std::vector<std::string> fichier1{
        "ETU-2026-001;14,5",
        "ETU-2026-002;9.75",
        "ETU-2026-003;17"
    };
    const std::vector<std::string> fichier2{
        "ETU-2026-004;12",
        "ETU-2026-005;25",      // note > 20
        "ligne sans separateur",
        "ETU-2026-006;11,234"   // trop de décimales
    };

    for (const auto* fichier : {&fichier1, &fichier2}) {
        try {
            carnet.importer(*fichier);
            std::cout << "Import reussi : " << fichier->size()
                      << " note(s) dans le carnet, carnet.taille() = "
                      << carnet.taille() << "\n";
        } catch (const ImportInvalide& e) {
            std::cout << "Import refuse : " << e.erreurs().size()
                      << " ligne(s) invalide(s)\n";
            for (const auto& erreur : e.erreurs()) {
                std::cout << "  " << erreur << "\n";
            }
            std::cout << "Le carnet contient toujours " << carnet.taille()
                      << " note(s)\n";
        }
    }
}