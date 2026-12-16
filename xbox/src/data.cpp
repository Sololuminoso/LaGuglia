#include "data.hpp"
#include <cstdlib>
#include <sstream>

namespace Data {

std::string intToStr(int v) {
    std::ostringstream oss;
    oss << v;
    return oss.str();
}

std::string className(HeroClass hc) {
    switch (hc) {
        case HC_FABBRO:     return "Torin, Fabbro delle Braci";
        case HC_TESSITRICE: return "Lyra, Tessitrice del Tempo";
        case HC_LUNARE:     return "Vesper, Cavaliere Lunare";
    }
    return "Eroe";
}

std::string classArchetypeTitle(HeroClass hc) {
    switch (hc) {
        case HC_FABBRO:     return "FABBRO DELLE BRACI";
        case HC_TESSITRICE: return "TESSITRICE DEL TEMPO";
        case HC_LUNARE:     return "CAVALIERE LUNARE";
    }
    return "";
}

std::string classSubtitle(HeroClass hc) {
    switch (hc) {
        case HC_FABBRO:     return "82 PV | Calore, Scudo Incandescente e Forgia";
        case HC_TESSITRICE: return "72 PV | Eco Temporale, Gelo e Controllo";
        case HC_LUNARE:     return "76 PV | Fasi Lunari, Eclissi e Rubavita";
    }
    return "";
}

std::string classLore(HeroClass hc) {
    switch (hc) {
        case HC_FABBRO:
            return "Un tempo forgiava le campane della Guglia. Ora impugna il maglio per spezzare l'orologio eterno.";
        case HC_TESSITRICE:
            return "Apprendista dell'Architetto Cavo, legge i fili del tempo spezzato per riscrivere ogni scontro.";
        case HC_LUNARE:
            return "Ultimo custode dell'Ordine dell'Eclissi: il suo potere muta tra la pace argentea e la furia cremisi.";
    }
    return "";
}

void setupPlayerClass(Player& p, HeroClass hc) {
    p = Player();
    p.classe = hc;
    p.nome = className(hc);
    p.mazzo.clear();
    p.reliquie.clear();
    p.pozioni.clear();

    if (hc == HC_FABBRO) {
        p.pv = p.pvMax = 82;
        for (int i = 0; i < 4; ++i) p.mazzo.push_back(makeCard(CID_COLPO));
        for (int i = 0; i < 4; ++i) p.mazzo.push_back(makeCard(CID_DIFESA));
        p.mazzo.push_back(makeCard(CID_MARTELLATA_ROVENTI));
        p.mazzo.push_back(makeCard(CID_TEMPERA_SCUDO));
        p.reliquie.push_back(makeRelic(RID_INCUDINE_PORTATILE));
        p.pozioni.push_back(makePotion(PID_CURA));
    } else if (hc == HC_TESSITRICE) {
        p.pv = p.pvMax = 72;
        for (int i = 0; i < 4; ++i) p.mazzo.push_back(makeCard(CID_COLPO));
        for (int i = 0; i < 4; ++i) p.mazzo.push_back(makeCard(CID_DIFESA));
        p.mazzo.push_back(makeCard(CID_LAMA_ECO));
        p.mazzo.push_back(makeCard(CID_STASI_CRISTALLO));
        p.reliquie.push_back(makeRelic(RID_PENDOLO_SPEZZATO));
        p.pozioni.push_back(makePotion(PID_ENERGIA));
    } else {
        p.pv = p.pvMax = 76;
        for (int i = 0; i < 4; ++i) p.mazzo.push_back(makeCard(CID_COLPO));
        for (int i = 0; i < 4; ++i) p.mazzo.push_back(makeCard(CID_DIFESA));
        p.mazzo.push_back(makeCard(CID_FENDENTE_ARGENTO));
        p.mazzo.push_back(makeCard(CID_PREGHIERA_LUNARE));
        p.reliquie.push_back(makeRelic(RID_TALISMANO_ECLISSI));
        p.pozioni.push_back(makePotion(PID_FORZA));
    }
}

static void refreshDescription(Card& c) {
    switch (c.id) {
        case CID_COLPO:
            c.descrizione = "Infligge " + intToStr(c.danno) + " danni."; break;
        case CID_DIFESA:
            c.descrizione = "Ottieni " + intToStr(c.scudo) + " Scudo."; break;
        case CID_MARTELLATA_ROVENTI:
            c.descrizione = intToStr(c.danno) + " danni. +" + intToStr(c.calore) + " Calore."; break;
        case CID_TEMPERA_SCUDO:
            c.descrizione = "+" + intToStr(c.scudo) + " Scudo e +" + intToStr(c.calore) + " Calore."; break;
        case CID_SOFFIO_FORGIA:
            c.descrizione = "+" + intToStr(c.calore) + " Calore, +" + intToStr(c.forza) + " Forza. Pesca 1."; break;
        case CID_INCUDINE_PESANTE:
            c.descrizione = intToStr(c.danno) + " danni, " + intToStr(c.vulnerabile) + " Vulnerabile."; break;
        case CID_SCUDO_INCANDESCENTE:
            c.descrizione = "+" + intToStr(c.scudo) + " Scudo. Consuma 2 Calore per +6 Scudo extra."; break;
        case CID_ONDA_MAGMA:
            c.descrizione = intToStr(c.danno) + " danni a TUTTI. +" + intToStr(c.calore) + " Calore."; break;
        case CID_FORGIA_ETERNA:
            c.descrizione = "Potere: +" + intToStr(c.calore) + " Calore e +" + intToStr(c.scudo) + " Scudo ogni turno."; break;
        case CID_CUORE_VULCANICO:
            c.descrizione = "Potere: I tuoi colpi di Calore (3+) infliggono +10 danni extra."; break;
        case CID_COLPO_FUSIONE:
            c.descrizione = intToStr(c.danno) + " danni +2 per ogni punto di Calore."; break;
        case CID_BRACI_SPARSE:
            c.descrizione = intToStr(c.danno) + " danni x" + intToStr(c.colpi) + " volte. +" + intToStr(c.calore) + " Calore."; break;

        case CID_LAMA_ECO:
            c.descrizione = intToStr(c.danno) + " danni. +" + intToStr(c.eco) + " Eco (prossima -1E)."; break;
        case CID_STASI_CRISTALLO:
            c.descrizione = "+" + intToStr(c.scudo) + " Scudo. Applica " + intToStr(c.gelo) + " Gelo."; break;
        case CID_CLESSIDRA_INVERSA:
            c.descrizione = "+" + intToStr(c.energia) + " Energia e pesca " + intToStr(c.pesca) + ". Esaurisci."; break;
        case CID_ONDA_GELO:
            c.descrizione = intToStr(c.danno) + " danni e " + intToStr(c.gelo) + " Gelo a TUTTI."; break;
        case CID_PRESAGIO:
            c.descrizione = "Pesca " + intToStr(c.pesca) + " carte. +" + intToStr(c.eco) + " Eco."; break;
        case CID_SPIRALE_TEMPORALE:
            c.descrizione = intToStr(c.danno) + " danni x" + intToStr(c.colpi) + ". +" + intToStr(c.eco) + " Eco."; break;
        case CID_DISTORSIONE:
            c.descrizione = "Potere: Ogni turno ottieni +1 Eco bonus."; break;
        case CID_FERMA_ISTANTE:
            c.descrizione = "+" + intToStr(c.scudo) + " Scudo, " + intToStr(c.debole) + " Debole a TUTTI."; break;
        case CID_SFERA_CRONO:
            c.descrizione = intToStr(c.danno) + " danni, " + intToStr(c.vulnerabile) + " Vuln e " + intToStr(c.gelo) + " Gelo."; break;
        case CID_RIFLESSO_ETERNITA:
            c.descrizione = "+" + intToStr(c.scudo) + " Scudo e +" + intToStr(c.destrezza) + " Destrezza."; break;

        case CID_FENDENTE_ARGENTO:
            c.descrizione = intToStr(c.danno) + " danni. Inverte la Fase Lunare."; break;
        case CID_PREGHIERA_LUNARE:
            c.descrizione = "+" + intToStr(c.scudo) + " Scudo. Se Crescente cura " + intToStr(c.cura) + " PV. Inverte Luna."; break;
        case CID_MORSO_ECLISSI:
            c.descrizione = intToStr(c.danno) + " danni. Se Luna Rossa cura " + intToStr(c.cura) + " PV."; break;
        case CID_VELO_NOTTURNO:
            c.descrizione = "+" + intToStr(c.scudo) + " Scudo. Passa a Luna Crescente. Pesca 1."; break;
        case CID_SPADA_LUNA_ROSSA:
            c.descrizione = intToStr(c.danno) + " danni. Passa a Luna Rossa. +" + intToStr(c.forza) + " Forza."; break;
        case CID_MAREA_CRESCENTE:
            c.descrizione = "+" + intToStr(c.scudo) + " Scudo e cura " + intToStr(c.cura) + " PV."; break;
        case CID_PATTO_ASTRALE:
            c.descrizione = "-" + intToStr(c.autoDanno) + " PV: +" + intToStr(c.energia) + " Energia, +" + intToStr(c.forza) + " Forza."; break;
        case CID_SANGUE_STELLARE:
            c.descrizione = intToStr(c.danno) + " danni a TUTTI. Inverte la Fase Lunare."; break;
        case CID_DANZA_CREPUSCOLO:
            c.descrizione = intToStr(c.danno) + " danni x" + intToStr(c.colpi) + ". Inverte Fase Lunare."; break;
        case CID_BENEDIZIONE_NOTTE:
            c.descrizione = "Potere: +4 Scudo (Crescente) o +2 Forza (Rossa) a inizio turno."; break;

        case CID_PARATA_FERRO:
            c.descrizione = "+" + intToStr(c.scudo) + " Scudo. Pesca " + intToStr(c.pesca) + " carta."; break;
        case CID_URLO_GUERRA:
            c.descrizione = "+" + intToStr(c.forza) + " Forza, pesca 1. Esaurisci."; break;
        case CID_COLPO_PRECISO:
            c.descrizione = intToStr(c.danno) + " danni e pesca " + intToStr(c.pesca) + " carta."; break;
        case CID_VAMPIRO:
            c.descrizione = intToStr(c.danno) + " danni, cura fino a " + intToStr(c.cura) + " PV."; break;
        case CID_FERITA:
            c.descrizione = "Non giocabile. Occupa spazio in mano."; break;
        case CID_BRUCIATURA:
            c.descrizione = "Non giocabile. A fine turno infligge 2 danni a te."; break;
    }
}

Card makeCard(CardId id, bool upgraded) {
    Card c;
    c.id = id;
    switch (id) {
        case CID_COLPO:
            c.nome = "Colpo"; c.tipo = CT_ATTACCO; c.rarita = CR_BASE;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 1; c.danno = 6;
            c.lore = "Un fendente diretto, affidabile contro ogni creatura della Guglia."; break;
        case CID_DIFESA:
            c.nome = "Difesa"; c.tipo = CT_ABILITA; c.rarita = CR_BASE;
            c.bersaglio = TT_SE_STESSO; c.costo = 1; c.scudo = 5;
            c.lore = "Alza la guardia per deviare i colpi nemici."; break;

        // Fabbro delle Braci
        case CID_MARTELLATA_ROVENTI:
            c.nome = "Martellata Rovente"; c.tipo = CT_ATTACCO; c.rarita = CR_BASE;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 1; c.danno = 7; c.calore = 2;
            c.lore = "Ogni battito sull'acciaio risveglia le braci dell'antica forgia."; break;
        case CID_TEMPERA_SCUDO:
            c.nome = "Tempera Scudo"; c.tipo = CT_ABILITA; c.rarita = CR_BASE;
            c.bersaglio = TT_SE_STESSO; c.costo = 1; c.scudo = 6; c.calore = 1;
            c.lore = "Tempra il metallo a caldo per renderlo impenetrabile."; break;
        case CID_SOFFIO_FORGIA:
            c.nome = "Soffio della Forgia"; c.tipo = CT_ABILITA; c.rarita = CR_NON_COMUNE;
            c.bersaglio = TT_SE_STESSO; c.costo = 1; c.calore = 2; c.forza = 1; c.pesca = 1;
            c.lore = "Il mantice soffia fuoco vivo nelle vene del fabbro."; break;
        case CID_INCUDINE_PESANTE:
            c.nome = "Maglio dell'Incudine"; c.tipo = CT_ATTACCO; c.rarita = CR_COMUNE;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 2; c.danno = 13; c.vulnerabile = 2;
            c.lore = "Un colpo così pesante da incrinare persino il bronzo."; break;
        case CID_SCUDO_INCANDESCENTE:
            c.nome = "Scudo Incandescente"; c.tipo = CT_ABILITA; c.rarita = CR_COMUNE;
            c.bersaglio = TT_SE_STESSO; c.costo = 1; c.scudo = 7;
            c.lore = "Le scintille fondono le lame nemiche prima dell'impatto."; break;
        case CID_ONDA_MAGMA:
            c.nome = "Onda di Magma"; c.tipo = CT_ATTACCO; c.rarita = CR_NON_COMUNE;
            c.bersaglio = TT_TUTTI_NEMICI; c.costo = 1; c.danno = 7; c.calore = 2;
            c.lore = "Un fiotto di metallo fuso travolge tutti gli avversari."; break;
        case CID_FORGIA_ETERNA:
            c.nome = "Forgia Eterna"; c.tipo = CT_POTERE; c.rarita = CR_RARA;
            c.bersaglio = TT_SE_STESSO; c.costo = 2; c.calore = 1; c.scudo = 4;
            c.lore = "La tua armatura diviene essa stessa una fornace vivente."; break;
        case CID_CUORE_VULCANICO:
            c.nome = "Cuore Vulcanico"; c.tipo = CT_POTERE; c.rarita = CR_RARA;
            c.bersaglio = TT_SE_STESSO; c.costo = 2;
            c.lore = "Quando il Calore esplode, nulla resiste alla fiamma."; break;
        case CID_COLPO_FUSIONE:
            c.nome = "Colpo di Fusione"; c.tipo = CT_ATTACCO; c.rarita = CR_NON_COMUNE;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 1; c.danno = 6;
            c.lore = "Trasforma tutto il Calore accumulato in pura potenza d'impatto."; break;
        case CID_BRACI_SPARSE:
            c.nome = "Pioggia di Braci"; c.tipo = CT_ATTACCO; c.rarita = CR_COMUNE;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 1; c.danno = 4; c.colpi = 2; c.calore = 1;
            c.lore = "Scintille ardenti piovono sul bersaglio in rapida sequenza."; break;

        // Tessitrice del Tempo
        case CID_LAMA_ECO:
            c.nome = "Lama d'Eco"; c.tipo = CT_ATTACCO; c.rarita = CR_BASE;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 1; c.danno = 6; c.eco = 1;
            c.lore = "Il taglio lascia una scia temporale che alleggerisce la mossa successiva."; break;
        case CID_STASI_CRISTALLO:
            c.nome = "Stasi di Cristallo"; c.tipo = CT_ABILITA; c.rarita = CR_BASE;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 1; c.scudo = 6; c.gelo = 2;
            c.lore = "Rallenta il battito dell'aria attorno al nemico."; break;
        case CID_CLESSIDRA_INVERSA:
            c.nome = "Clessidra Inversa"; c.tipo = CT_ABILITA; c.rarita = CR_NON_COMUNE;
            c.bersaglio = TT_SE_STESSO; c.costo = 0; c.energia = 2; c.pesca = 2; c.esaurisci = true;
            c.lore = "Capovolge la sabbia dorata per rubare secondi al futuro."; break;
        case CID_ONDA_GELO:
            c.nome = "Onda di Gelo"; c.tipo = CT_ATTACCO; c.rarita = CR_COMUNE;
            c.bersaglio = TT_TUTTI_NEMICI; c.costo = 1; c.danno = 6; c.gelo = 2;
            c.lore = "Una brezza cristallina rallenta ogni nemico nella sala."; break;
        case CID_PRESAGIO:
            c.nome = "Presagio"; c.tipo = CT_ABILITA; c.rarita = CR_COMUNE;
            c.bersaglio = TT_SE_STESSO; c.costo = 0; c.pesca = 2; c.eco = 1;
            c.lore = "Sbirci oltre il velo del prossimo istante."; break;
        case CID_SPIRALE_TEMPORALE:
            c.nome = "Spirale Temporale"; c.tipo = CT_ATTACCO; c.rarita = CR_NON_COMUNE;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 2; c.danno = 5; c.colpi = 3; c.eco = 1;
            c.lore = "Tre fendenti scoccati nello stesso battito di ciglia."; break;
        case CID_DISTORSIONE:
            c.nome = "Distorsione"; c.tipo = CT_POTERE; c.rarita = CR_RARA;
            c.bersaglio = TT_SE_STESSO; c.costo = 2;
            c.lore = "Il tempo stesso si piega attorno alle tue mani."; break;
        case CID_FERMA_ISTANTE:
            c.nome = "Ferma l'Istante"; c.tipo = CT_ABILITA; c.rarita = CR_NON_COMUNE;
            c.bersaglio = TT_TUTTI_NEMICI; c.costo = 1; c.scudo = 8; c.debole = 2;
            c.lore = "Congela la furia dei nemici per un respiro."; break;
        case CID_SFERA_CRONO:
            c.nome = "Sfera Crono"; c.tipo = CT_ATTACCO; c.rarita = CR_RARA;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 2; c.danno = 14; c.vulnerabile = 2; c.gelo = 3;
            c.lore = "Una sfera di vetro liquido che frantuma le difese."; break;
        case CID_RIFLESSO_ETERNITA:
            c.nome = "Riflesso d'Eternità"; c.tipo = CT_ABILITA; c.rarita = CR_NON_COMUNE;
            c.bersaglio = TT_SE_STESSO; c.costo = 2; c.scudo = 13; c.destrezza = 2;
            c.lore = "Ogni movimento diventa preciso come gli ingranaggi del cielo."; break;

        // Cavaliere Lunare
        case CID_FENDENTE_ARGENTO:
            c.nome = "Fendente d'Argento"; c.tipo = CT_ATTACCO; c.rarita = CR_BASE;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 1; c.danno = 6; c.cambiaLuna = 1;
            c.lore = "La lama curva richiama il mutare della luna."; break;
        case CID_PREGHIERA_LUNARE:
            c.nome = "Preghiera Lunare"; c.tipo = CT_ABILITA; c.rarita = CR_BASE;
            c.bersaglio = TT_SE_STESSO; c.costo = 1; c.scudo = 6; c.cura = 2; c.cambiaLuna = 1;
            c.lore = "Un canto silenzioso che lenisce le ferite sotto la luna crescente."; break;
        case CID_MORSO_ECLISSI:
            c.nome = "Morso dell'Eclissi"; c.tipo = CT_ATTACCO; c.rarita = CR_COMUNE;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 1; c.danno = 8; c.cura = 4;
            c.lore = "Quando l'astro è rosso sangue, la lama si nutre della preda."; break;
        case CID_VELO_NOTTURNO:
            c.nome = "Velo Notturno"; c.tipo = CT_ABILITA; c.rarita = CR_COMUNE;
            c.bersaglio = TT_SE_STESSO; c.costo = 1; c.scudo = 8; c.pesca = 1; c.cambiaLuna = 3;
            c.lore = "Avvolge il cavaliere nella luce argentea della Luna Crescente."; break;
        case CID_SPADA_LUNA_ROSSA:
            c.nome = "Spada Luna Rossa"; c.tipo = CT_ATTACCO; c.rarita = CR_NON_COMUNE;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 1; c.danno = 9; c.forza = 1; c.cambiaLuna = 2;
            c.lore = "Evoca la Luna Rossa e risveglia la sete di battaglia."; break;
        case CID_MAREA_CRESCENTE:
            c.nome = "Marea Crescente"; c.tipo = CT_ABILITA; c.rarita = CR_NON_COMUNE;
            c.bersaglio = TT_SE_STESSO; c.costo = 1; c.scudo = 8; c.cura = 4;
            c.lore = "Le maree rispondono al richiamo d'argento."; break;
        case CID_PATTO_ASTRALE:
            c.nome = "Patto Astrale"; c.tipo = CT_ABILITA; c.rarita = CR_NON_COMUNE;
            c.bersaglio = TT_SE_STESSO; c.costo = 0; c.autoDanno = 3; c.energia = 2; c.forza = 1;
            c.lore = "Offri poche gocce di sangue per spezzare i limiti mortali."; break;
        case CID_SANGUE_STELLARE:
            c.nome = "Sangue Stellare"; c.tipo = CT_ATTACCO; c.rarita = CR_NON_COMUNE;
            c.bersaglio = TT_TUTTI_NEMICI; c.costo = 1; c.danno = 8; c.cambiaLuna = 1;
            c.lore = "Un arco cremisi spazza l'intera stanza e ribalta l'astro."; break;
        case CID_DANZA_CREPUSCOLO:
            c.nome = "Danza del Crepuscolo"; c.tipo = CT_ATTACCO; c.rarita = CR_RARA;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 2; c.danno = 7; c.colpi = 3; c.cambiaLuna = 1;
            c.lore = "Tre colpi fluidi come l'ombra tra giorno e notte."; break;
        case CID_BENEDIZIONE_NOTTE:
            c.nome = "Spirito dell'Eclissi"; c.tipo = CT_POTERE; c.rarita = CR_RARA;
            c.bersaglio = TT_SE_STESSO; c.costo = 2;
            c.lore = "Sposa entrambe le facce della luna in eterno equilibrio."; break;

        // Condivise
        case CID_PARATA_FERRO:
            c.nome = "Parata Reattiva"; c.tipo = CT_ABILITA; c.rarita = CR_COMUNE;
            c.bersaglio = TT_SE_STESSO; c.costo = 1; c.scudo = 8; c.pesca = 1;
            c.lore = "Trasforma una difesa rapida in un'occasione per contrattaccare."; break;
        case CID_URLO_GUERRA:
            c.nome = "Urlo di Guerra"; c.tipo = CT_ABILITA; c.rarita = CR_NON_COMUNE;
            c.bersaglio = TT_SE_STESSO; c.costo = 0; c.forza = 2; c.pesca = 1; c.esaurisci = true;
            c.lore = "Un grido che echeggia nelle volte della Guglia."; break;
        case CID_COLPO_PRECISO:
            c.nome = "Colpo Preciso"; c.tipo = CT_ATTACCO; c.rarita = CR_COMUNE;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 1; c.danno = 7; c.pesca = 1;
            c.lore = "Colpisce un punto scoperto mantenendo il ritmo."; break;
        case CID_VAMPIRO:
            c.nome = "Sifone d'Ombra"; c.tipo = CT_ATTACCO; c.rarita = CR_RARA;
            c.bersaglio = TT_NEMICO_SINGOLO; c.costo = 2; c.danno = 11; c.cura = 5;
            c.lore = "Ruba l'energia vitale cristallizzata nel nemico."; break;

        // Stati
        case CID_FERITA:
            c.nome = "Ferita"; c.tipo = CT_STATO; c.rarita = CR_SPECIALE;
            c.bersaglio = TT_NESSUNO; c.costo = 0; c.giocabile = false;
            c.lore = "Una ferita profonda che intralcia i movimenti."; break;
        case CID_BRUCIATURA:
            c.nome = "Bruciatura"; c.tipo = CT_STATO; c.rarita = CR_SPECIALE;
            c.bersaglio = TT_NESSUNO; c.costo = 0; c.giocabile = false;
            c.lore = "Scintille ardenti che scottano a fine turno."; break;
    }
    refreshDescription(c);
    if (upgraded) upgradeCard(c);
    return c;
}

bool canUpgrade(const Card& c) {
    return !c.potenziata && c.tipo != CT_STATO;
}

void upgradeCard(Card& c) {
    if (!canUpgrade(c)) return;
    c.potenziata = true;
    c.nome += "+";
    switch (c.id) {
        case CID_COLPO:               c.danno = 9; break;
        case CID_DIFESA:              c.scudo = 8; break;
        case CID_MARTELLATA_ROVENTI:  c.danno = 10; c.calore = 3; break;
        case CID_TEMPERA_SCUDO:       c.scudo = 9; c.calore = 2; break;
        case CID_SOFFIO_FORGIA:       c.calore = 3; c.forza = 2; break;
        case CID_INCUDINE_PESANTE:    c.danno = 17; c.vulnerabile = 3; break;
        case CID_SCUDO_INCANDESCENTE: c.scudo = 10; break;
        case CID_ONDA_MAGMA:          c.danno = 10; c.calore = 3; break;
        case CID_FORGIA_ETERNA:       c.calore = 2; c.scudo = 6; break;
        case CID_CUORE_VULCANICO:     c.costo = 1; break;
        case CID_COLPO_FUSIONE:       c.danno = 9; break;
        case CID_BRACI_SPARSE:        c.danno = 6; break;
        case CID_LAMA_ECO:            c.danno = 9; break;
        case CID_STASI_CRISTALLO:     c.scudo = 9; c.gelo = 3; break;
        case CID_CLESSIDRA_INVERSA:   c.pesca = 3; break;
        case CID_ONDA_GELO:           c.danno = 9; c.gelo = 3; break;
        case CID_PRESAGIO:            c.pesca = 3; break;
        case CID_SPIRALE_TEMPORALE:   c.danno = 7; break;
        case CID_DISTORSIONE:         c.costo = 1; break;
        case CID_FERMA_ISTANTE:       c.scudo = 11; c.debole = 3; break;
        case CID_SFERA_CRONO:         c.danno = 18; c.gelo = 4; break;
        case CID_RIFLESSO_ETERNITA:   c.scudo = 17; c.destrezza = 3; break;
        case CID_FENDENTE_ARGENTO:    c.danno = 9; break;
        case CID_PREGHIERA_LUNARE:    c.scudo = 8; c.cura = 4; break;
        case CID_MORSO_ECLISSI:       c.danno = 11; c.cura = 6; break;
        case CID_VELO_NOTTURNO:       c.scudo = 11; break;
        case CID_SPADA_LUNA_ROSSA:    c.danno = 12; c.forza = 2; break;
        case CID_MAREA_CRESCENTE:     c.scudo = 11; c.cura = 6; break;
        case CID_PATTO_ASTRALE:       c.forza = 2; break;
        case CID_SANGUE_STELLARE:     c.danno = 11; break;
        case CID_DANZA_CREPUSCOLO:    c.danno = 9; break;
        case CID_BENEDIZIONE_NOTTE:   c.costo = 1; break;
        case CID_PARATA_FERRO:        c.scudo = 11; break;
        case CID_URLO_GUERRA:         c.forza = 3; break;
        case CID_COLPO_PRECISO:       c.danno = 10; break;
        case CID_VAMPIRO:             c.danno = 14; c.cura = 8; break;
        case CID_FERITA:
        case CID_BRUCIATURA:          break;
    }
    refreshDescription(c);
}

std::vector<CardId> getRewardCardPool(HeroClass hc) {
    std::vector<CardId> pool;
    pool.push_back(CID_PARATA_FERRO);
    pool.push_back(CID_URLO_GUERRA);
    pool.push_back(CID_COLPO_PRECISO);
    pool.push_back(CID_VAMPIRO);

    if (hc == HC_FABBRO) {
        pool.push_back(CID_MARTELLATA_ROVENTI);
        pool.push_back(CID_TEMPERA_SCUDO);
        pool.push_back(CID_SOFFIO_FORGIA);
        pool.push_back(CID_INCUDINE_PESANTE);
        pool.push_back(CID_SCUDO_INCANDESCENTE);
        pool.push_back(CID_ONDA_MAGMA);
        pool.push_back(CID_FORGIA_ETERNA);
        pool.push_back(CID_CUORE_VULCANICO);
        pool.push_back(CID_COLPO_FUSIONE);
        pool.push_back(CID_BRACI_SPARSE);
    } else if (hc == HC_TESSITRICE) {
        pool.push_back(CID_LAMA_ECO);
        pool.push_back(CID_STASI_CRISTALLO);
        pool.push_back(CID_CLESSIDRA_INVERSA);
        pool.push_back(CID_ONDA_GELO);
        pool.push_back(CID_PRESAGIO);
        pool.push_back(CID_SPIRALE_TEMPORALE);
        pool.push_back(CID_DISTORSIONE);
        pool.push_back(CID_FERMA_ISTANTE);
        pool.push_back(CID_SFERA_CRONO);
        pool.push_back(CID_RIFLESSO_ETERNITA);
    } else {
        pool.push_back(CID_FENDENTE_ARGENTO);
        pool.push_back(CID_PREGHIERA_LUNARE);
        pool.push_back(CID_MORSO_ECLISSI);
        pool.push_back(CID_VELO_NOTTURNO);
        pool.push_back(CID_SPADA_LUNA_ROSSA);
        pool.push_back(CID_MAREA_CRESCENTE);
        pool.push_back(CID_PATTO_ASTRALE);
        pool.push_back(CID_SANGUE_STELLARE);
        pool.push_back(CID_DANZA_CREPUSCOLO);
        pool.push_back(CID_BENEDIZIONE_NOTTE);
    }
    return pool;
}

int getCardShopPrice(const Card& c) {
    int base = 50;
    if (c.rarita == CR_NON_COMUNE) base = 75;
    else if (c.rarita == CR_RARA) base = 125;
    if (c.potenziata) base += 25;
    return base;
}

Relic makeRelic(RelicId id) {
    switch (id) {
        case RID_INCUDINE_PORTATILE:
            return Relic(id, "Incudine Portatile", "Ogni 3 attacchi in scontro: +4 Scudo e +1 Calore.");
        case RID_PENDOLO_SPEZZATO:
            return Relic(id, "Pendolo Spezzato", "+1 Pesca al turno 1; Scudo extra pari alle carte giocate.");
        case RID_TALISMANO_ECLISSI:
            return Relic(id, "Talismano dell'Eclissi", "Invertire la Luna infligge 4 danni a tutti o da' +4 Scudo.");
        case RID_LANTERNA_ANTICA:
            return Relic(id, "Lanterna Antica", "+1 Energia nel primo turno di ogni combattimento.");
        case RID_PIETRA_AMBRA:
            return Relic(id, "Pietra d'Ambra", "Inizia ogni combattimento con +7 Scudo.");
        case RID_ZANNA_LUPO:
            return Relic(id, "Zanna di Lupo", "+2 Forza all'inizio di ogni combattimento.");
        case RID_BORSA_VIAGGIO:
            return Relic(id, "Zaino del Viandante", "Pesca +2 carte nel primo turno.");
        case RID_CLESSIDRA_FERRO:
            return Relic(id, "Clessidra di Ferro", "All'inizio di ogni turno infligge 3 danni a tutti.");
        case RID_AMULETO_ORO:
            return Relic(id, "Amuleto d'Oro", "+35% Oro ottenuto dai combattimenti.");
        case RID_CORONA_CENERE:
            return Relic(id, "Corona di Cenere", "Artefatto: +1 Energia massima per tutta la scalata!", true);
        case RID_PRISMA_VETRO:
            return Relic(id, "Prisma di Vetro", "Artefatto: +2 Destrezza all'inizio di ogni combattimento!", true);
        case RID_CUORE_STELLA:
            return Relic(id, "Cuore di Stella", "Artefatto: Cura 8 PV alla fine di ogni combattimento!", true);
        case RID_SCUDO_SPECCHIO:
            return Relic(id, "Scudo Specchio", "Artefatto: Inizi ogni combattimento con +12 Scudo!", true);
    }
    return Relic(RID_INCUDINE_PORTATILE, "Incudine Portatile", "");
}

std::vector<RelicId> getCollectibleRelics(const Player& p) {
    std::vector<RelicId> list;
    RelicId all[] = {
        RID_LANTERNA_ANTICA, RID_PIETRA_AMBRA, RID_ZANNA_LUPO,
        RID_BORSA_VIAGGIO, RID_CLESSIDRA_FERRO, RID_AMULETO_ORO
    };
    int count = sizeof(all) / sizeof(all[0]);
    for (int i = 0; i < count; ++i) {
        if (!p.hasRelic(all[i])) list.push_back(all[i]);
    }
    return list;
}

Relic randomArtifact(const Player& p, int act) {
    if (act == 1 && !p.hasRelic(RID_CORONA_CENERE)) return makeRelic(RID_CORONA_CENERE);
    if (act == 2 && !p.hasRelic(RID_PRISMA_VETRO)) return makeRelic(RID_PRISMA_VETRO);
    RelicId arts[] = {RID_CUORE_STELLA, RID_SCUDO_SPECCHIO, RID_CORONA_CENERE, RID_PRISMA_VETRO};
    for (int i = 0; i < 4; ++i) {
        if (!p.hasRelic(arts[i])) return makeRelic(arts[i]);
    }
    std::vector<RelicId> other = getCollectibleRelics(p);
    if (!other.empty()) return makeRelic(other[static_cast<size_t>(std::rand()) % other.size()]);
    return makeRelic(RID_AMULETO_ORO);
}

Potion makePotion(PotionId id) {
    switch (id) {
        case PID_CURA:      return Potion(id, "Pozione Vitale", "Cura 22 PV.");
        case PID_FORZA:     return Potion(id, "Pozione di Forza", "+3 Forza nello scontro.");
        case PID_SCUDO:     return Potion(id, "Pozione di Pietra", "Ottieni +16 Scudo.");
        case PID_ESPLOSIVA: return Potion(id, "Fiala Esplosiva", "18 danni a TUTTI i nemici.");
        case PID_ENERGIA:   return Potion(id, "Elisir d'Energia", "+2 Energia questo turno.");
    }
    return Potion(PID_CURA, "Pozione Vitale", "Cura 22 PV.");
}

Potion randomPotion() {
    return makePotion(static_cast<PotionId>(std::rand() % 5));
}

int getPotionShopPrice(const Potion& p) {
    if (p.id == PID_CURA) return 55;
    if (p.id == PID_ENERGIA) return 60;
    return 45;
}

Enemy makeEnemy(EnemyKind kind) {
    Enemy e;
    e.kind = kind;
    switch (kind) {
        // Atto 1
        case EK_MELMA:             e.nome = "Melma Acida"; e.pv = e.pvMax = 28; break;
        case EK_CULTISTA:          e.nome = "Cultista Cenere"; e.pv = e.pvMax = 35; break;
        case EK_GOBLIN:            e.nome = "Goblin Predone"; e.pv = e.pvMax = 20; break;
        case EK_PIPISTRELLO:       e.nome = "Pipistrello Ombra"; e.pv = e.pvMax = 24; break;
        case EK_SENTINELLA:        e.nome = "Sentinella Bronzo"; e.pv = e.pvMax = 68; e.isElite = true; break;
        case EK_RAGNO_TESSITORE:   e.nome = "Ragno Tessitore"; e.pv = e.pvMax = 62; e.isElite = true; break;
        case EK_BOSS_RE_RUGGINE:   e.nome = "Il Re Ruggine"; e.pv = e.pvMax = 125; e.isBoss = true; e.spine = 2; break;
        // Atto 2
        case EK_AUTOMA_VETRO:      e.nome = "Automa di Vetro"; e.pv = e.pvMax = 44; e.spine = 2; break;
        case EK_LADRO:             e.nome = "Ladro d'Ombra"; e.pv = e.pvMax = 42; break;
        case EK_ALCHIMISTA:        e.nome = "Alchimista Folle"; e.pv = e.pvMax = 48; break;
        case EK_SPETTRO_CAMPANA:   e.nome = "Spettro Campana"; e.pv = e.pvMax = 46; break;
        case EK_GOLEM_MAGMA:       e.nome = "Golem di Magma"; e.pv = e.pvMax = 88; e.isElite = true; break;
        case EK_INQUISITORE:       e.nome = "Inquisitore Argento"; e.pv = e.pvMax = 84; e.isElite = true; break;
        case EK_BOSS_ARCHITETTO:   e.nome = "Architetto Cavo"; e.pv = e.pvMax = 165; e.isBoss = true; break;
        // Atto 3
        case EK_CAVALIERE_ECLISSI: e.nome = "Cavaliere Eclissi"; e.pv = e.pvMax = 64; e.enrage = true; break;
        case EK_DIVORATORE_STELLE: e.nome = "Divoratore Stelle"; e.pv = e.pvMax = 60; break;
        case EK_IDRA_OSSIDIANA:    e.nome = "Idra d'Ossidiana"; e.pv = e.pvMax = 110; e.isElite = true; e.rigenerazione = 5; break;
        case EK_BOSS_OROLOGIAIO:   e.nome = "Orologiaio Eclissi"; e.pv = e.pvMax = 215; e.isBoss = true; e.spine = 3; break;
    }
    rollEnemyIntent(e);
    return e;
}

void rollEnemyIntent(Enemy& e) {
    EnemyIntent in;
    int t = e.turno;
    switch (e.kind) {
        case EK_MELMA:
            if (t % 2 == 0) { in.tipo = IT_ATTACCO; in.danno = 8; in.descrizione = "Attacco acido"; }
            else { in.tipo = IT_ATTACCO_DEBUFF; in.danno = 5; in.deboleApplica = 1; in.scudo = 4; in.descrizione = "Sputo corrosivo"; }
            break;
        case EK_CULTISTA:
            if (t == 0) { in.tipo = IT_BUFF; in.forzaBuff = 3; in.descrizione = "Rituale (+3 Forza)"; }
            else { in.tipo = IT_ATTACCO; in.danno = 6; in.descrizione = "Pugnale rituale"; }
            break;
        case EK_GOBLIN:
            if ((t + std::rand()) % 3 == 0) { in.tipo = IT_DIFESA_BUFF; in.scudo = 6; in.forzaBuff = 1; in.descrizione = "Guardia (+Scudo, +1 Forza)"; }
            else { in.tipo = IT_ATTACCO; in.danno = 7; in.descrizione = "Colpo rapido"; }
            break;
        case EK_PIPISTRELLO:
            if (t % 2 == 0) { in.tipo = IT_ATTACCO; in.danno = 3; in.colpi = 2; in.descrizione = "Morsi rapidi"; }
            else { in.tipo = IT_ATTACCO_DEBUFF; in.danno = 5; in.deboleApplica = 1; in.descrizione = "Stridio assordante"; }
            break;
        case EK_SENTINELLA:
            if (t % 3 == 0) { in.tipo = IT_DIFESA_BUFF; in.scudo = 14; in.forzaBuff = 2; in.descrizione = "Bastione (+Scudo, +Forza)"; }
            else if (t % 3 == 1) { in.tipo = IT_ATTACCO; in.danno = 15; in.descrizione = "Mazza colossale"; }
            else { in.tipo = IT_DEBUFF_STATO; in.danno = 9; in.feriteAggiunte = 2; in.descrizione = "Frantuma (+2 Ferite)"; }
            break;
        case EK_RAGNO_TESSITORE:
            if (t % 2 == 0) { in.tipo = IT_ATTACCO_DEBUFF; in.danno = 8; in.velenoApplica = 3; in.descrizione = "Morso velenoso (+3 Veleno)"; }
            else { in.tipo = IT_ATTACCO; in.danno = 5; in.colpi = 3; in.deboleApplica = 1; in.descrizione = "Ragnatela e zanne"; }
            break;
        case EK_BOSS_RE_RUGGINE:
            if (t % 3 == 0) { in.tipo = IT_DIFESA_BUFF; in.scudo = 16; in.spineBuff = 1; in.descrizione = "Scudo Spinoso (+16 Scudo, +1 Spine)"; }
            else if (t % 3 == 1) { in.tipo = IT_CARICA_PESANTE; in.danno = 18; in.descrizione = "Colpo della Corona!"; }
            else { in.tipo = IT_DEBUFF_STATO; in.danno = 10; in.feriteAggiunte = 2; in.vulnerabileApplica = 2; in.descrizione = "Ruggine (+2 Ferite, Vuln)"; }
            break;

        case EK_AUTOMA_VETRO:
            if (t % 2 == 0) { in.tipo = IT_DIFESA_BUFF; in.scudo = 10; in.spineBuff = 1; in.descrizione = "Lame rotanti (+10 Scudo, +1 Spine)"; }
            else { in.tipo = IT_ATTACCO; in.danno = 12; in.descrizione = "Raggio prismatico"; }
            break;
        case EK_LADRO:
            if (t % 3 == 1) { in.tipo = IT_ATTACCO_DEBUFF; in.danno = 7; in.vulnerabileApplica = 2; in.descrizione = "Imboscata (Vulnerabile)"; }
            else { in.tipo = IT_ATTACCO; in.danno = 6; in.colpi = 2; in.descrizione = "Doppio taglio"; }
            break;
        case EK_ALCHIMISTA:
            if (t % 3 == 0) { in.tipo = IT_ATTACCO_DEBUFF; in.danno = 7; in.velenoApplica = 3; in.descrizione = "Fiala acida (+3 Veleno)"; }
            else if (t % 3 == 1) { in.tipo = IT_CURA_BUFF; in.curaAmt = 8; in.forzaBuff = 2; in.descrizione = "Elisir (+8 PV, +2 Forza)"; }
            else { in.tipo = IT_ATTACCO; in.danno = 12; in.descrizione = "Esplosione chimica"; }
            break;
        case EK_SPETTRO_CAMPANA:
            if (t % 2 == 0) { in.tipo = IT_DEBUFF_STATO; in.danno = 9; in.deboleApplica = 2; in.bruciatureAggiunte = 1; in.descrizione = "Rintocco (+Debole, Bruciatura)"; }
            else { in.tipo = IT_ATTACCO; in.danno = 14; in.descrizione = "Tocco spettrale"; }
            break;
        case EK_GOLEM_MAGMA:
            if (t % 2 == 0) { in.tipo = IT_ATTACCO; in.danno = 7; in.colpi = 2; in.descrizione = "Pugni gemelli"; }
            else { in.tipo = IT_DEBUFF_STATO; in.danno = 12; in.bruciatureAggiunte = 2; in.descrizione = "Eruzione (+2 Bruciature)"; }
            break;
        case EK_INQUISITORE:
            if (t % 3 == 0) { in.tipo = IT_CURA_BUFF; in.curaAmt = 10; in.scudo = 12; in.descrizione = "Preghiera d'Argento (+10 PV, +12 Scudo)"; }
            else if (t % 3 == 1) { in.tipo = IT_ATTACCO; in.danno = 16; in.descrizione = "Lancia sacra"; }
            else { in.tipo = IT_ATTACCO_DEBUFF; in.danno = 10; in.vulnerabileApplica = 2; in.descrizione = "Condanna (Vulnerabile)"; }
            break;
        case EK_BOSS_ARCHITETTO:
            if (t % 4 == 0) { in.tipo = IT_DIFESA_BUFF; in.scudo = 22; in.forzaBuff = 2; in.descrizione = "Cupola di Vetro (+22 Scudo, +2 Forza)"; }
            else if (t % 4 == 1) { in.tipo = IT_ATTACCO; in.danno = 8; in.colpi = 3; in.descrizione = "Schegge del Tempo (x3)"; }
            else if (t % 4 == 2) { in.tipo = IT_DEBUFF_STATO; in.danno = 11; in.deboleApplica = 2; in.feriteAggiunte = 2; in.descrizione = "Frattura (+Debole, +2 Ferite)"; }
            else { in.tipo = IT_CARICA_PESANTE; in.danno = 24; in.descrizione = "COLLASSO DIMENSIONALE!"; }
            break;

        case EK_CAVALIERE_ECLISSI:
            if (t % 2 == 0) { in.tipo = IT_ATTACCO_DIFESA; in.danno = 13; in.scudo = 8; in.descrizione = "Fendente e parata"; }
            else { in.tipo = IT_ATTACCO; in.danno = 16; in.descrizione = "Spada dell'Eclissi"; }
            break;
        case EK_DIVORATORE_STELLE:
            if (t % 2 == 0) { in.tipo = IT_ATTACCO_DEBUFF; in.danno = 11; in.vulnerabileApplica = 2; in.deboleApplica = 2; in.descrizione = "Vuoto Cosmico (Vuln+Deb)"; }
            else { in.tipo = IT_ATTACCO; in.danno = 9; in.colpi = 2; in.descrizione = "Morsi astrali"; }
            break;
        case EK_IDRA_OSSIDIANA:
            if (t % 2 == 0) { in.tipo = IT_ATTACCO; in.danno = 6; in.colpi = 3; in.descrizione = "Triplo morso d'ossidiana"; }
            else { in.tipo = IT_DEBUFF_STATO; in.danno = 12; in.velenoApplica = 4; in.scudo = 10; in.descrizione = "Soffio tossico (+4 Veleno)"; }
            break;
        case EK_BOSS_OROLOGIAIO:
            if (t % 4 == 0) { in.tipo = IT_DIFESA_BUFF; in.scudo = 24; in.forzaBuff = 3; in.spineBuff = 1; in.descrizione = "Ingranaggio Eterno (+Scudo, +Forza, +Spine)"; }
            else if (t % 4 == 1) { in.tipo = IT_ATTACCO; in.danno = 10; in.colpi = 3; in.descrizione = "Danza delle Lancette (x3)"; }
            else if (t % 4 == 2) { in.tipo = IT_DEBUFF_STATO; in.danno = 14; in.vulnerabileApplica = 2; in.bruciatureAggiunte = 2; in.descrizione = "Fiamma dell'Eclissi (+2 Bruciature)"; }
            else { in.tipo = IT_CARICA_PESANTE; in.danno = 30; in.descrizione = "MEZZANOTTE ASSOLUTA!"; }
            break;
    }
    e.intento = in;
}

std::vector<EnemyKind> pickEncounter(int act, int floor, bool isMiniboss, bool isBoss) {
    std::vector<EnemyKind> res;
    if (isBoss) {
        if (act == 1) res.push_back(EK_BOSS_RE_RUGGINE);
        else if (act == 2) res.push_back(EK_BOSS_ARCHITETTO);
        else res.push_back(EK_BOSS_OROLOGIAIO);
        return res;
    }
    if (isMiniboss) {
        if (act == 1) res.push_back((std::rand() % 2 == 0) ? EK_SENTINELLA : EK_RAGNO_TESSITORE);
        else if (act == 2) res.push_back((std::rand() % 2 == 0) ? EK_GOLEM_MAGMA : EK_INQUISITORE);
        else res.push_back(EK_IDRA_OSSIDIANA);
        return res;
    }

    int r = std::rand() % 3;
    if (act == 1) {
        if (floor <= 2) {
            if (r == 0) res.push_back(EK_MELMA);
            else if (r == 1) res.push_back(EK_CULTISTA);
            else { res.push_back(EK_GOBLIN); res.push_back(EK_PIPISTRELLO); }
        } else {
            if (r == 0) { res.push_back(EK_GOBLIN); res.push_back(EK_GOBLIN); }
            else if (r == 1) { res.push_back(EK_CULTISTA); res.push_back(EK_PIPISTRELLO); }
            else { res.push_back(EK_MELMA); res.push_back(EK_GOBLIN); }
        }
    } else if (act == 2) {
        if (r == 0) { res.push_back(EK_AUTOMA_VETRO); res.push_back(EK_PIPISTRELLO); }
        else if (r == 1) { res.push_back(EK_ALCHIMISTA); res.push_back(EK_LADRO); }
        else { res.push_back(EK_SPETTRO_CAMPANA); res.push_back(EK_AUTOMA_VETRO); }
    } else {
        if (r == 0) { res.push_back(EK_CAVALIERE_ECLISSI); }
        else if (r == 1) { res.push_back(EK_DIVORATORE_STELLE); res.push_back(EK_SPETTRO_CAMPANA); }
        else { res.push_back(EK_CAVALIERE_ECLISSI); res.push_back(EK_LADRO); }
    }
    return res;
}

std::string actName(int act) {
    if (act == 1) return "ATTO I: CATACOMBE DI CENERE";
    if (act == 2) return "ATTO II: CITTA' SOSPESA DI VETRO";
    return "ATTO III: CUORE DELL'ECLISSI";
}

std::string actStoryIntro(int act) {
    if (act == 1) {
        return "Secoli fa, l'Orologiaio eresse la Guglia per fermare il tempo e salvare il regno da un sole morente. "
               "Ma il prezzo fu terribile: la torre spacco' il mondo in tre regni prigionieri dell'eternita'. "
               "Ai piedi della Guglia giacciono le Catacombe di Cenere, sorvegliate dal Re Ruggine.";
    }
    if (act == 2) {
        return "Sconfitto il Re Ruggine, l'ascensore di bronzo ti solleva oltre le nuvole, nella Citta' Sospesa di Vetro. "
               "Qui l'Architetto Cavo tesse illusioni di cristallo e automi senza anima per proteggere l'ascesa verso l'Eclissi.";
    }
    return "Oltre i ponti di cristallo arde il Cuore dell'Eclissi. Un sole nero pulsa nel cielo cremisi. "
           "In cima al decimo piano ti attende l'Orologiaio: solo spezzando il suo pendolo il tempo tornera' a scorrere.";
}

std::string cardTypeLabel(CardType t) {
    switch (t) {
        case CT_ATTACCO: return "Attacco";
        case CT_ABILITA: return "Abilità";
        case CT_POTERE:  return "Potere";
        case CT_STATO:   return "Stato";
    }
    return "";
}

std::string cardRarityLabel(CardRarity r) {
    switch (r) {
        case CR_BASE:       return "Base";
        case CR_COMUNE:     return "Comune";
        case CR_NON_COMUNE: return "Non Comune";
        case CR_RARA:       return "Rara";
        case CR_SPECIALE:   return "Speciale";
    }
    return "";
}

} // namespace Data
