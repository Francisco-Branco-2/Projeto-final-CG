#pragma once

// Distâncias em unidades do mundo, tempos em segundos.
class Movimento {
public:
    explicit Movimento(double comprimento);
    void atualizar(double segundos, bool avancar, bool recuar);
    void alternarPausa() { emPausa = !emPausa; }
    void reiniciar();
    void pararPorColisao(double distanciaSegura);

    double distancia() const { return s; }
    double velocidade() const { return v; }
    bool pausado() const { return emPausa; }

private:
    double limite;
    double s = 0.0, v = 0.0;
    bool emPausa = false;
    int travagem = 0;
};
