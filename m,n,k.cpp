#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <algorithm>
#include <climits>
#include <cassert>
#include <cstdlib>
#include <ctime>

using namespace std;


const int VAL_INF  = 1000000; // Infinito en caso de ganar
const int VAL_DRAW = 0;       // 0 en caso de empate


struct Metrics {
    long long nodes_visited = 0;
    long long nodes_pruned = 0;
    int max_depth_reached = 0;
    long long execution_time_us = 0;
};

class State {
public:
    enum Players { P2 = -1, EMPTY = 0, P1 = 1 };
    
    int M, N, K;
    int to_move;
    int filled;
    vector<vector<int>> sq;
    static const vector<char> DISP;

    State(int m, int n, int k) : M(m), N(n), K(k) {
        sq.assign(M, vector<int>(N, EMPTY));
        to_move = P1; 
        filled = 0;
    }

    bool full() const { return filled >= M * N; }
    int get_cell(int x, int y) const { return sq[x][y]; }
    int get_to_move() const { return to_move; }

    bool make_move(int x, int y) {
        if (x < 0 || x >= M || y < 0 || y >= N || sq[x][y] != EMPTY) return false;
        sq[x][y] = to_move;
        to_move = -to_move;
        filled++;
        return true;
    }

    void undo_move(int x, int y) {
        assert(x >= 0 && x < M && y >= 0 && y < N);
        sq[x][y] = EMPTY;
        to_move = -to_move;
        filled--;
    }

    void print() const {
        for (int i = 0; i < M; ++i) {
            for (int j = 0; j < N; ++j) {
                if (sq[i][j] == P1) cout << DISP[0];
                else if (sq[i][j] == P2) cout << DISP[2];
                else cout << DISP[1];
                cout << " ";
            }
            cout << "\n";
        }
    }
};

const vector<char> State::DISP = { 'X', '-', 'O' };

//VERIFICADOR DE VICTORIA
int verificar_victoria(const State &st) {
    int M = st.M, N = st.N, K = st.K;
    int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

    for (int r = 0; r < M; ++r) {
        for (int c = 0; c < N; ++c) {
            int p = st.get_cell(r, c);
            if (p == State::EMPTY) continue;

            for (int d = 0; d < 4; ++d) {
                int dr = dirs[d][0];
                int dc = dirs[d][1];
                int count = 1;

                for (int step = 1; step < K; ++step) {
                    int nr = r + dr * step;
                    int nc = c + dc * step;
                    if (nr >= 0 && nr < M && nc >= 0 && nc < N && st.get_cell(nr, nc) == p) {
                        count++;
                    } else {
                        break;
                    }
                }
                if (count == K) return p;
            }
        }
    }
    return State::EMPTY;
}

// --- EVALUACIÓN HEURÍSTICA DE TABLEROS INTERMEDIOS ---
int evaluar_heuristica(const State &st, int jugador) {
    int M = st.M, N = st.N, K = st.K;
    int score = 0;
    int dirs[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

    for (int r = 0; r < M; ++r) {
        for (int c = 0; c < N; ++c) {
            for (int d = 0; d < 4; ++d) {
                int dr = dirs[d][0];
                int dc = dirs[d][1];
                
                int count_player = 0;
                int count_opponent = 0;
                bool viable = true;

                for (int step = 0; step < K; ++step) {
                    int nr = r + dr * step;
                    int nc = c + dc * step;

                    if (nr >= 0 && nr < M && nc >= 0 && nc < N) {
                        int cell = st.get_cell(nr, nc);
                        if (cell == jugador) count_player++;
                        else if (cell == -jugador) count_opponent++;
                    } else {
                        viable = false;
                        break;
                    }
                }

                if (viable) {
                    if (count_opponent == 0 && count_player > 0) score += (count_player * count_player);
                    if (count_player == 0 && count_opponent > 0) score -= (count_opponent * count_opponent);
                }
            }
        }
    }
    return score;
}

// 0: AGENTE HUMANO
void human_player(const State &st, int &out_x, int &out_y) {
    while (true) {
        cout << "Ingresa tu movimiento [Fila Columna]: ";
        if (cin >> out_x >> out_y) {
            if (out_x >= 0 && out_x < st.M && out_y >= 0 && out_y < st.N && st.get_cell(out_x, out_y) == State::EMPTY) {
                break;
            }
        }
        cout << "Invalido. Reintenta.\n";
    }
}

// 1: AGENTE ALEATORIO
void aleatory_player(const State &st, int &out_x, int &out_y) {
    vector<pair<int, int>> disponibles;
    for (int i = 0; i < st.M; ++i) {
        for (int j = 0; j < st.N; ++j) {
            if (st.get_cell(i, j) == State::EMPTY) disponibles.push_back({i, j});
        }
    }
    if (disponibles.empty()) return;
    int idx = rand() % disponibles.size();
    out_x = disponibles[idx].first;
    out_y = disponibles[idx].second;
}

// 2: AGENTE MINMAX
int minimax_score(State &st, int autor_ia, int depth, int max_h, Metrics &met) {
    met.nodes_visited++;
    met.max_depth_reached = max(met.max_depth_reached, depth);

    int ganador = verificar_victoria(st);
    if (ganador == autor_ia) return VAL_INF - depth;  
    if (ganador == -autor_ia) return -VAL_INF + depth; 
    if (st.full()) return VAL_DRAW;
    if (depth >= max_h) return evaluar_heuristica(st, autor_ia); 

    int jugador_actual = st.get_to_move();

    if (jugador_actual == autor_ia) {
        int mejor_puntaje = INT_MIN;
        for (int i = 0; i < st.M; ++i) {
            for (int j = 0; j < st.N; ++j) {
                if (st.get_cell(i, j) == State::EMPTY) {
                    st.make_move(i, j);
                    int puntaje = minimax_score(st, autor_ia, depth + 1, max_h, met);
                    st.undo_move(i, j);
                    mejor_puntaje = max(mejor_puntaje, puntaje);
                }
            }
        }
        return mejor_puntaje;
    } else {
        int peor_puntaje = INT_MAX;
        for (int i = 0; i < st.M; ++i) {
            for (int j = 0; j < st.N; ++j) {
                if (st.get_cell(i, j) == State::EMPTY) {
                    st.make_move(i, j);
                    int puntaje = minimax_score(st, autor_ia, depth + 1, max_h, met);
                    st.undo_move(i, j);
                    peor_puntaje = min(peor_puntaje, puntaje);
                }
            }
        }
        return peor_puntaje;
    }
}

void minimax_player(State &st, int &out_x, int &out_y, int max_h, Metrics &met) {
    int autor_ia = st.get_to_move();
    int mejor_val = INT_MIN;
    out_x = -1; out_y = -1;

    for (int i = 0; i < st.M; ++i) {
        for (int j = 0; j < st.N; ++j) {
            if (st.get_cell(i, j) == State::EMPTY) {
                st.make_move(i, j);
                int move_val = minimax_score(st, autor_ia, 1, max_h, met);
                st.undo_move(i, j);
                if (move_val > mejor_val) {
                    mejor_val = move_val;
                    out_x = i; out_y = j;
                }
            }
        }
    }
}

// 3: AGENTE NEGAMAX
int negamax_score(State &st, int depth, int max_h, Metrics &met) {
    met.nodes_visited++;
    met.max_depth_reached = max(met.max_depth_reached, depth);

    int jugador_actual = st.get_to_move();
    int ganador = verificar_victoria(st);
    if (ganador == jugador_actual) return VAL_INF - depth;
    if (ganador == -jugador_actual) return -VAL_INF + depth;
    if (st.full()) return VAL_DRAW;
    if (depth >= max_h) return evaluar_heuristica(st, jugador_actual);

    int mejor_puntaje = INT_MIN;
    for (int i = 0; i < st.M; ++i) {
        for (int j = 0; j < st.N; ++j) {
            if (st.get_cell(i, j) == State::EMPTY) {
                st.make_move(i, j);
                int puntaje = -negamax_score(st, depth + 1, max_h, met);
                st.undo_move(i, j);
                mejor_puntaje = max(mejor_puntaje, puntaje);
            }
        }
    }
    return mejor_puntaje;
}

void negamax_player(State &st, int &out_x, int &out_y, int max_h, Metrics &met) {
    int mejor_val = INT_MIN;
    out_x = -1; out_y = -1;

    for (int i = 0; i < st.M; ++i) {
        for (int j = 0; j < st.N; ++j) {
            if (st.get_cell(i, j) == State::EMPTY) {
                st.make_move(i, j);
                int move_val = -negamax_score(st, 1, max_h, met);
                st.undo_move(i, j);
                if (move_val > mejor_val) {
                    mejor_val = move_val;
                    out_x = i; out_y = j;
                }
            }
        }
    }
}

// 4: AGENTE ALPHABETA
int alphabeta_score(State &st, int autor_ia, int alpha, int beta, int depth, int max_h, Metrics &met) {
    met.nodes_visited++;
    met.max_depth_reached = max(met.max_depth_reached, depth);

    int ganador = verificar_victoria(st);
    if (ganador == autor_ia) return VAL_INF - depth;
    if (ganador == -autor_ia) return -VAL_INF + depth;
    if (st.full()) return VAL_DRAW;
    if (depth >= max_h) return evaluar_heuristica(st, autor_ia);

    int jugador_actual = st.get_to_move();

    if (jugador_actual == autor_ia) {
        int mejor_puntaje = INT_MIN;
        for (int i = 0; i < st.M; ++i) {
            for (int j = 0; j < st.N; ++j) {
                if (st.get_cell(i, j) == State::EMPTY) {
                    st.make_move(i, j);
                    int puntaje = alphabeta_score(st, autor_ia, alpha, beta, depth + 1, max_h, met);
                    st.undo_move(i, j);
                    mejor_puntaje = max(mejor_puntaje, puntaje);
                    alpha = max(alpha, mejor_puntaje);
                    if (beta <= alpha) {
                        met.nodes_pruned++;
                        break;
                    }
                }
            }
            if (beta <= alpha) break;
        }
        return mejor_puntaje;
    } else {
        int peor_puntaje = INT_MAX;
        for (int i = 0; i < st.M; ++i) {
            for (int j = 0; j < st.N; ++j) {
                if (st.get_cell(i, j) == State::EMPTY) {
                    st.make_move(i, j);
                    int puntaje = alphabeta_score(st, autor_ia, alpha, beta, depth + 1, max_h, met);
                    st.undo_move(i, j);
                    peor_puntaje = min(peor_puntaje, puntaje);
                    beta = min(beta, peor_puntaje);
                    if (beta <= alpha) {
                        met.nodes_pruned++;
                        break;
                    }
                }
            }
            if (beta <= alpha) break;
        }
        return peor_puntaje;
    }
}

void alphabeta_player(State &st, int &out_x, int &out_y, int max_h, Metrics &met) {
    int autor_ia = st.get_to_move();
    int mejor_val = INT_MIN;
    out_x = -1; out_y = -1;

    for (int i = 0; i < st.M; ++i) {
        for (int j = 0; j < st.N; ++j) {
            if (st.get_cell(i, j) == State::EMPTY) {
                st.make_move(i, j);
                int move_val = alphabeta_score(st, autor_ia, INT_MIN, INT_MAX, 1, max_h, met);
                st.undo_move(i, j);
                if (move_val > mejor_val) {
                    mejor_val = move_val;
                    out_x = i; out_y = j;
                }
            }
        }
    }
}

//FUNCIÓN PRINCIPAL
int main(int argc, char* argv[]) {
    srand(time(nullptr));

    if (argc < 7) {
        cout << "Argumentos insuficientes.\n";
        cout << "Formato requerido: ./Mnk <M> <N> <K> <Agent1> <Agent2> <H>\n";
        return 1;
    }

    int M = atoi(argv[1]);
    int N = atoi(argv[2]);
    int K = atoi(argv[3]);
    int agent1 = atoi(argv[4]);
    int agent2 = atoi(argv[5]);
    int H = atoi(argv[6]);

    State st(M, N, K);
    cout << "--------------------INICIO DEL JUEGO -------------------------\n";
    cout << "\nTamanio del tablero " << M << "x" << N << ", K (condicion de victoria)=" << K << ", H (profundidad)=" << H << ")\n";

    while (!st.full() && verificar_victoria(st) == 0) {
        cout << "\nTablero:\n";
        st.print();

        int px = -1, py = -1;
        int jugador_actual = st.get_to_move();
        int agente_actual = (jugador_actual == State::P1) ? agent1 : agent2;

        Metrics met;
        auto start = chrono::high_resolution_clock::now();

        if (agente_actual == 0) human_player(st, px, py);
        else if (agente_actual == 1) aleatory_player(st, px, py);
        else if (agente_actual == 2) minimax_player(st, px, py, H, met);
        else if (agente_actual == 3) negamax_player(st, px, py, H, met);
        else if (agente_actual == 4) alphabeta_player(st, px, py, H, met);

        auto end = chrono::high_resolution_clock::now();
        met.execution_time_us = chrono::duration_cast<chrono::microseconds>(end - start).count();

        st.make_move(px, py);
        cout << "Jugador " << (jugador_actual == State::P1 ? "1 (X)" : "2 (O)") 
             << " jugo en: (" << px << ", " << py << ")\n";
        
        if (agente_actual >= 2) {
            cout << " > [Metricas] Nodos: " << met.nodes_visited 
                 << " | Podas: " << met.nodes_pruned 
                 << " | Profundidad alcanzada: " << met.max_depth_reached 
                 << " | Tiempo: " << met.execution_time_us << " us\n";
        }
    }

    cout << "\n=== TABLERO FINAL ===\n";
    st.print();

    int ganador = verificar_victoria(st);
    if (ganador == State::P1) cout << "Resultado: Gano Jugador 1 (X)\n";
    else if (ganador == State::P2) cout << "Resultado: Gano Jugador 2 (O)\n";
    else cout << "Resultado: Empate\n";

    return 0;
}