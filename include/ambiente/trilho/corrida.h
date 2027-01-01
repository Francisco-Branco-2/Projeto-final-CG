#pragma once

class Corrida {
public:
    explicit Corrida(double comprimento);
    void reiniciar();
    void atualizar(double segundos, double distancia, bool avancar);
    void concluir();

    bool iniciada() const { return emCurso || concluida; }
    bool finalizada() const { return concluida; }
    double tempo() const { return tempoDecorrido; }

    static double velocidadeKmH(double unidadesPorSegundo,
                                double metrosPorUnidade = 1.0);

private:
    double limite;
    double tempoDecorrido = 0.0;
    bool emCurso = false;
    bool concluida = false;
};
