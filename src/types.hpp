#ifndef TYPES_HPP
#define TYPES_HPP

#include <string>
#include <vector>

enum HeroClass {
    HC_FABBRO = 0,      // Fabbro delle Braci (Calore & Forgia)
    HC_TESSITRICE,      // Tessitrice del Tempo (Eco & Gelo)
    HC_LUNARE           // Cavaliere Lunare (Fasi Lunari & Sangue)
};

enum MoonPhase {
    MP_CRESCENTE = 0,   // Fase blu/argento: +Scudo e Cura
    MP_ROSSA            // Fase cremisi: +Danno e Rubavita
};

enum CardType {
    CT_ATTACCO = 0,
    CT_ABILITA,
    CT_POTERE,
    CT_STATO
};

enum CardRarity {
    CR_BASE = 0,
    CR_COMUNE,
    CR_NON_COMUNE,
    CR_RARA,
    CR_SPECIALE
};

enum TargetType {
    TT_NESSUNO = 0,
    TT_NEMICO_SINGOLO,
    TT_TUTTI_NEMICI,
    TT_SE_STESSO
};

enum CardId {
    // Base
    CID_COLPO = 0,
    CID_DIFESA,

    // Archetipo 1: Fabbro delle Braci
    CID_MARTELLATA_ROVENTI,
    CID_TEMPERA_SCUDO,
    CID_SOFFIO_FORGIA,
    CID_INCUDINE_PESANTE,
    CID_SCUDO_INCANDESCENTE,
    CID_ONDA_MAGMA,
    CID_FORGIA_ETERNA,
    CID_CUORE_VULCANICO,
    CID_COLPO_FUSIONE,
    CID_BRACI_SPARSE,

    // Archetipo 2: Tessitrice del Tempo
    CID_LAMA_ECO,
    CID_STASI_CRISTALLO,
    CID_CLESSIDRA_INVERSA,
    CID_ONDA_GELO,
    CID_PRESAGIO,
    CID_SPIRALE_TEMPORALE,
    CID_DISTORSIONE,
    CID_FERMA_ISTANTE,
    CID_SFERA_CRONO,
    CID_RIFLESSO_ETERNITA,

    // Archetipo 3: Cavaliere Lunare
    CID_FENDENTE_ARGENTO,
    CID_PREGHIERA_LUNARE,
    CID_MORSO_ECLISSI,
    CID_VELO_NOTTURNO,
    CID_SPADA_LUNA_ROSSA,
    CID_MAREA_CRESCENTE,
    CID_PATTO_ASTRALE,
    CID_SANGUE_STELLARE,
    CID_DANZA_CREPUSCOLO,
    CID_BENEDIZIONE_NOTTE,

    // Condivise / Neutre
    CID_PARATA_FERRO,
    CID_URLO_GUERRA,
    CID_COLPO_PRECISO,
    CID_VAMPIRO,

    // Carte Stato / Maledizione
    CID_FERITA,
    CID_BRUCIATURA
};

struct Card {
    CardId id;
    std::string nome;
    std::string descrizione;
    std::string lore;
    CardType tipo;
    CardRarity rarita;
    TargetType bersaglio;
    int costo;
    int danno;
    int colpi;
    int scudo;
    int pesca;
    int forza;
    int destrezza;
    int energia;
    int vulnerabile;
    int debole;
    int veleno;
    int calore;         // Fabbro: guadagna calore
    int eco;            // Tessitrice: prossima carta ottiene bonus / riduce costo
    int gelo;           // Tessitrice: riduce danni nemico (come debole cumulabile o gelo)
    int cambiaLuna;     // Lunare: 1 = inverte fase lunare, 2 = forza Luna Rossa, 3 = forza Crescente
    int cura;
    int autoDanno;
    bool esaurisci;
    bool potenziata;
    bool giocabile;

    Card()
        : id(CID_COLPO),
          tipo(CT_ATTACCO),
          rarita(CR_BASE),
          bersaglio(TT_NEMICO_SINGOLO),
          costo(1),
          danno(0),
          colpi(1),
          scudo(0),
          pesca(0),
          forza(0),
          destrezza(0),
          energia(0),
          vulnerabile(0),
          debole(0),
          veleno(0),
          calore(0),
          eco(0),
          gelo(0),
          cambiaLuna(0),
          cura(0),
          autoDanno(0),
          esaurisci(false),
          potenziata(false),
          giocabile(true) {}
};

enum RelicId {
    RID_INCUDINE_PORTATILE = 0, // Fabbro starter
    RID_PENDOLO_SPEZZATO,       // Tessitrice starter
    RID_TALISMANO_ECLISSI,      // Lunare starter
    RID_LANTERNA_ANTICA,
    RID_PIETRA_AMBRA,
    RID_ZANNA_LUPO,
    RID_BORSA_VIAGGIO,
    RID_CLESSIDRA_FERRO,
    RID_AMULETO_ORO,
    RID_CORONA_CENERE,          // Artefatto Boss Atto 1
    RID_PRISMA_VETRO,           // Artefatto Boss Atto 2
    RID_CUORE_STELLA,           // Artefatto Tesoro/Miniboss
    RID_SCUDO_SPECCHIO          // Artefatto Tesoro/Miniboss
};

struct Relic {
    RelicId id;
    std::string nome;
    std::string descrizione;
    bool isArtifact;

    Relic() : id(RID_INCUDINE_PORTATILE), isArtifact(false) {}
    Relic(RelicId i, const std::string& n, const std::string& d, bool art = false)
        : id(i), nome(n), descrizione(d), isArtifact(art) {}
};

enum PotionId {
    PID_CURA = 0,
    PID_FORZA,
    PID_SCUDO,
    PID_ESPLOSIVA,
    PID_ENERGIA
};

struct Potion {
    PotionId id;
    std::string nome;
    std::string descrizione;

    Potion() : id(PID_CURA) {}
    Potion(PotionId i, const std::string& n, const std::string& d)
        : id(i), nome(n), descrizione(d) {}
};

enum IntentType {
    IT_ATTACCO = 0,
    IT_ATTACCO_DIFESA,
    IT_ATTACCO_DEBUFF,
    IT_DIFESA_BUFF,
    IT_BUFF,
    IT_DEBUFF_STATO,
    IT_CARICA_PESANTE,
    IT_CURA_BUFF
};

struct EnemyIntent {
    IntentType tipo;
    int danno;
    int colpi;
    int scudo;
    int forzaBuff;
    int spineBuff;
    int curaAmt;
    int deboleApplica;
    int vulnerabileApplica;
    int velenoApplica;
    int feriteAggiunte;
    int bruciatureAggiunte;
    std::string descrizione;

    EnemyIntent()
        : tipo(IT_ATTACCO),
          danno(0),
          colpi(1),
          scudo(0),
          forzaBuff(0),
          spineBuff(0),
          curaAmt(0),
          deboleApplica(0),
          vulnerabileApplica(0),
          velenoApplica(0),
          feriteAggiunte(0),
          bruciatureAggiunte(0) {}
};

enum EnemyKind {
    // Atto 1: Catacombe di Cenere
    EK_MELMA = 0,
    EK_CULTISTA,
    EK_GOBLIN,
    EK_PIPISTRELLO,
    EK_SENTINELLA,      // Miniboss Atto 1
    EK_RAGNO_TESSITORE, // Miniboss Atto 1
    EK_BOSS_RE_RUGGINE, // Boss Atto 1

    // Atto 2: Citta' Sospesa di Vetro
    EK_AUTOMA_VETRO,
    EK_LADRO,
    EK_ALCHIMISTA,
    EK_SPETTRO_CAMPANA,
    EK_GOLEM_MAGMA,     // Miniboss Atto 2
    EK_INQUISITORE,     // Miniboss Atto 2
    EK_BOSS_ARCHITETTO, // Boss Atto 2

    // Atto 3: Cuore dell'Eclissi
    EK_CAVALIERE_ECLISSI,
    EK_DIVORATORE_STELLE,
    EK_IDRA_OSSIDIANA,  // Miniboss Atto 3
    EK_BOSS_OROLOGIAIO  // Boss Finale Atto 3
};

struct Enemy {
    EnemyKind kind;
    std::string nome;
    int pv;
    int pvMax;
    int scudo;
    int forza;
    int spine;
    int rigenerazione;
    int vulnerabile;
    int debole;
    int veleno;
    int gelo;
    int turno;
    bool enrage;
    bool isElite;
    bool isBoss;
    EnemyIntent intento;
    float flashTimer;
    float lungeOffset;

    Enemy()
        : kind(EK_MELMA),
          pv(30),
          pvMax(30),
          scudo(0),
          forza(0),
          spine(0),
          rigenerazione(0),
          vulnerabile(0),
          debole(0),
          veleno(0),
          gelo(0),
          turno(0),
          enrage(false),
          isElite(false),
          isBoss(false),
          flashTimer(0.0f),
          lungeOffset(0.0f) {}
};

struct Player {
    HeroClass classe;
    std::string nome;
    int pv;
    int pvMax;
    int oro;
    int energiaMax;
    int maxPozioni;

    // Stato di combattimento
    int scudo;
    int forza;
    int destrezza;
    int vulnerabile;
    int debole;
    int veleno;
    int scudoFineTurno;
    int forzaOgniTurno;
    int calore;
    int calorePerTurno;
    int ecoCariche;
    int attacchiGiocatiTurno;
    int carteGiocateScorsoTurno;
    MoonPhase faseLunare;
    bool forgiaEterna;
    bool spiritoAstrale;

    // Progresso storia / NPC ricorrenti tra i 3 Atti
    int vesperaIncontri;
    int torinIncontri;
    int kaelIncontri;

    std::vector<Card> mazzo;
    std::vector<Relic> reliquie;
    std::vector<Potion> pozioni;

    Player()
        : classe(HC_FABBRO),
          nome("Fabbro delle Braci"),
          pv(80),
          pvMax(80),
          oro(99),
          energiaMax(3),
          maxPozioni(3),
          scudo(0),
          forza(0),
          destrezza(0),
          vulnerabile(0),
          debole(0),
          veleno(0),
          scudoFineTurno(0),
          forzaOgniTurno(0),
          calore(0),
          calorePerTurno(0),
          ecoCariche(0),
          attacchiGiocatiTurno(0),
          carteGiocateScorsoTurno(0),
          faseLunare(MP_CRESCENTE),
          forgiaEterna(false),
          spiritoAstrale(false),
          vesperaIncontri(0),
          torinIncontri(0),
          kaelIncontri(0) {}

    bool hasRelic(RelicId rid) const {
        for (size_t i = 0; i < reliquie.size(); ++i) {
            if (reliquie[i].id == rid) return true;
        }
        return false;
    }

    void resetCombatStates() {
        scudo = 0;
        forza = 0;
        destrezza = 0;
        vulnerabile = 0;
        debole = 0;
        veleno = 0;
        scudoFineTurno = 0;
        forzaOgniTurno = 0;
        calore = 0;
        calorePerTurno = 0;
        ecoCariche = 0;
        attacchiGiocatiTurno = 0;
        carteGiocateScorsoTurno = 0;
        faseLunare = MP_CRESCENTE;
        forgiaEterna = false;
        spiritoAstrale = false;
    }
};

// --- Mappa ramificata stile Slay the Spire (10 piani per Atto x 3 Atti) ---

enum RoomType {
    RT_COMBATTIMENTO = 0,
    RT_MINIBOSS,
    RT_EVENTO,
    RT_MERCANTE,
    RT_FALO,
    RT_TESORO,
    RT_BOSS
};

struct MapNode {
    int floor;
    int col;
    RoomType tipo;
    std::vector<int> nextCols; // indici di nodo sul piano successivo
    bool visited;

    MapNode() : floor(0), col(0), tipo(RT_COMBATTIMENTO), visited(false) {}
};

struct ActMap {
    int actNumber; // 1, 2, 3
    std::string actName;
    std::string actSubtitle;
    static const int FLOORS = 10;
    std::vector<MapNode> layers[FLOORS];
    int currentFloor; // -1 prima di scegliere piano 0
    int currentCol;

    ActMap() : actNumber(1), currentFloor(-1), currentCol(0) {}
};

enum NpcId {
    NPC_NARRATORE = 0,
    NPC_VESPERA,
    NPC_TORIN,
    NPC_KAEL
};

struct FloatingText {
    float x;
    float y;
    float vy;
    float timer;
    unsigned int color;
    std::string text;
};

#endif
