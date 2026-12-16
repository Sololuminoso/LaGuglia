#include "map2d.hpp"
#include "data.hpp"
#include <cstdlib>

namespace Map2D {

ActMap generateActMap(int actNumber) {
    ActMap map;
    map.actNumber = actNumber;
    map.actName = Data::actName(actNumber);
    map.currentFloor = -1;
    map.currentCol = 0;

    // 10 piani (0..9) stile Slay the Spire con bivi connessi
    const int counts[ActMap::FLOORS] = {2, 3, 3, 3, 2, 3, 3, 2, 2, 1};

    for (int f = 0; f < ActMap::FLOORS; ++f) {
        int n = counts[f];
        for (int c = 0; c < n; ++c) {
            MapNode node;
            node.floor = f;
            node.col = c;
            if (f == 0) {
                node.tipo = RT_COMBATTIMENTO;
            } else if (f == 4 || f == 8) {
                node.tipo = RT_FALO;
            } else if (f == 5) {
                // Piano 6: Miniboss o Tesoro/Combattimento
                node.tipo = (c == 1) ? RT_MINIBOSS : ((c == 0) ? RT_COMBATTIMENTO : RT_EVENTO);
            } else if (f == 9) {
                node.tipo = RT_BOSS;
            } else if (f == 2) {
                if (c == 0) node.tipo = RT_MERCANTE;
                else if (c == 1) node.tipo = RT_COMBATTIMENTO;
                else node.tipo = RT_EVENTO;
            } else if (f == 6) {
                if (c == 0) node.tipo = RT_TESORO;
                else if (c == 1) node.tipo = RT_MERCANTE;
                else node.tipo = RT_COMBATTIMENTO;
            } else if (f == 7) {
                node.tipo = (c == 0) ? RT_MINIBOSS : RT_EVENTO;
            } else {
                int r = std::rand() % 10;
                if (r < 5) node.tipo = RT_COMBATTIMENTO;
                else if (r < 8) node.tipo = RT_EVENTO;
                else node.tipo = RT_MERCANTE;
            }
            map.layers[f].push_back(node);
        }
    }

    // Collega i nodi tra piano f e f+1 senza mai lasciare nodi orfani
    for (int f = 0; f < ActMap::FLOORS - 1; ++f) {
        int curN = static_cast<int>(map.layers[f].size());
        int nxtN = static_cast<int>(map.layers[f + 1].size());

        std::vector<bool> nxtHasIn(static_cast<size_t>(nxtN), false);
        for (int c = 0; c < curN; ++c) {
            int mapped = (c * nxtN) / curN;
            if (mapped >= nxtN) mapped = nxtN - 1;
            map.layers[f][static_cast<size_t>(c)].nextCols.push_back(mapped);
            nxtHasIn[static_cast<size_t>(mapped)] = true;

            // Connessione extra per creare veri bivi!
            if (nxtN > 1 && (std::rand() % 2 == 0)) {
                int alt = (mapped + 1 < nxtN) ? (mapped + 1) : (mapped - 1);
                map.layers[f][static_cast<size_t>(c)].nextCols.push_back(alt);
                nxtHasIn[static_cast<size_t>(alt)] = true;
            }
        }
        // Assicura che ogni nodo del piano successivo sia raggiungibile
        for (int nc = 0; nc < nxtN; ++nc) {
            if (!nxtHasIn[static_cast<size_t>(nc)]) {
                int src = (nc * curN) / nxtN;
                if (src >= curN) src = curN - 1;
                map.layers[f][static_cast<size_t>(src)].nextCols.push_back(nc);
            }
        }
    }

    return map;
}

bool isNodeReachable(const ActMap& map, int floor, int col) {
    if (floor == 0 && map.currentFloor == -1) return true;
    if (floor != map.currentFloor + 1) return false;
    if (map.currentFloor < 0 || map.currentFloor >= ActMap::FLOORS - 1) return false;
    const MapNode& prev = map.layers[map.currentFloor][static_cast<size_t>(map.currentCol)];
    for (size_t i = 0; i < prev.nextCols.size(); ++i) {
        if (prev.nextCols[i] == col) return true;
    }
    return false;
}

} // namespace Map2D
