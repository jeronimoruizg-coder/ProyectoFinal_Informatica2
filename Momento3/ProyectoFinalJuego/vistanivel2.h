#ifndef VISTANIVEL2_H
#define VISTANIVEL2_H

#include <QMediaPlayer>
#include <QAudioOutput>
#include <QSoundEffect>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QKeyEvent>
#include <QTimer>
#include <QColor>
#include <QGraphicsEllipseItem>
#include <QPushButton>
#include <QGraphicsProxyWidget>
#include <QGraphicsPixmapItem>
#include <QPixmap>
#include <QMessageBox>
#include <stdexcept>
#include <vector>
#include "nivel2.h"

class VistaNivel2 : public QGraphicsView
{
    Q_OBJECT
private:
    Nivel2 nivel;
    QGraphicsScene *escena;
    QTimer *temporizador;

    // Posicion donde empieza a dibujarse el mapa dentro de la ventana
    static const int MARGEN_X = 280;
    static const int MARGEN_Y = 48;

    //--------------------------------------------------- Mapa -------------------------------------//
    // Capa 1: el piso, en todas las casillas
    QGraphicsPixmapItem *figurasPiso[Mapa::FILAS][Mapa::COLUMNAS];
    // Capa 2: paredes y puerta encima del piso (se esconde en los pasillos)
    QGraphicsPixmapItem *figurasCasillas[Mapa::FILAS][Mapa::COLUMNAS];

    // Para la animacion de la caja rompiendose
    int tipoAnterior[Mapa::FILAS][Mapa::COLUMNAS];
    int cuadrosRompiendose[Mapa::FILAS][Mapa::COLUMNAS];

    void crearMapa();
    void actualizarMapaGrafico();
    QColor colorCasilla(int tipo);

    // Sprites del mapa
    std::vector<QPixmap> spritesPiso;
    std::vector<QPixmap> spritesParedFija;
    std::vector<QPixmap> spritesParedRompible;
    std::vector<QPixmap> spritesRompiendose;
    std::vector<QPixmap> spritesPuertaCerrada;
    std::vector<QPixmap> spritesPuertaAbierta;
    void cargarSpritesMapa();


    //--------------------------------------------------- Dexter -----------------------------------//
    QGraphicsPixmapItem *figuraDexter;
    void actualizarDexter();

    // Animacion de caminar en cada direccion (6 fotogramas cada una)
    std::vector<QPixmap> caminataArriba;
    std::vector<QPixmap> caminataAbajo;
    std::vector<QPixmap> caminataIzquierda;
    std::vector<QPixmap> caminataDerecha;

    // Animacion de reposo (cuando esta quieto)
    std::vector<QPixmap> reposoArriba;
    std::vector<QPixmap> reposoAbajo;
    std::vector<QPixmap> reposoIzquierda;
    std::vector<QPixmap> reposoDerecha;

    // Animacion de disparo (cuando presiona J con la pistola)
    std::vector<QPixmap> disparoArriba;
    std::vector<QPixmap> disparoAbajo;
    std::vector<QPixmap> disparoIzquierda;
    std::vector<QPixmap> disparoDerecha;
    int cuadrosDisparo;   // cuantos cuadros le faltan a la animacion de disparo

    // Animacion de cuando el armadillo lo empuja
    std::vector<QPixmap> empujadoArriba;
    std::vector<QPixmap> empujadoAbajo;
    std::vector<QPixmap> empujadoIzquierda;
    std::vector<QPixmap> empujadoDerecha;
    int cuadrosEmpujado;                            // cuadros que le faltan a la animacion
    bool estabaEmpujado;                            // para detectar el momento del golpe
    const std::vector<QPixmap> *animacionEmpujado;  // la que toca segun el empujon

    // Animacion de muerte (cuando se queda sin vidas)
    std::vector<QPixmap> muerteArriba;
    std::vector<QPixmap> muerteAbajo;
    std::vector<QPixmap> muerteIzquierda;
    std::vector<QPixmap> muerteDerecha;
    int cuadrosMuerte;   // -1 = sigue vivo; si no, cuadros que faltan para el mensaje

    bool spritesCargados;

    void cargarAnimacion(std::vector<QPixmap> &sprites, QString prefijo, int cantidad);
    void cargarSpritesDexter();

    // Contador de vidas
    QGraphicsTextItem *textoVidas;
    void actualizarContadorVidas();

    //--------------------------------------------------- Bombas -----------------------------------//
    // Una figura por cada bomba del nivel
    std::vector<QGraphicsPixmapItem*> figurasBombas;
    // Una figura por cada casilla con fuego
    std::vector<QGraphicsPixmapItem*> figurasFuego;
    void actualizarBombasGraficas();
    void actualizarFuegoGrafico();

    // Sprites de la bomba: la mecha se va acortando
    std::vector<QPixmap> spritesMecha;
    QPixmap spriteSemilla;   // la semilla del nivel 1 de Jerónimo

    // Piezas de la explosion en cruz (5 fotogramas cada una)
    std::vector<QPixmap> fuegoCentro;
    std::vector<QPixmap> fuegoHorizontal;
    std::vector<QPixmap> fuegoVertical;
    std::vector<QPixmap> puntaArriba;
    std::vector<QPixmap> puntaAbajo;
    std::vector<QPixmap> puntaIzquierda;
    std::vector<QPixmap> puntaDerecha;

    void cargarSpritesBomba();

    //--------------------------------------------------- Enemigos ---------------------------------//

    std::vector<QGraphicsPixmapItem*> figurasNieblas;
    void actualizarNieblasGraficas();

    // Sprites de la niebla: 0 = abajo, 1 = arriba, 2 = izquierda, 3 = derecha
    std::vector<QPixmap> nieblaFlotando[4];
    std::vector<QPixmap> nieblaMuerte;
    void cargarSpritesNiebla();

    std::vector<QGraphicsPixmapItem*> figurasArmadillos;
    void actualizarArmadillosGraficos();

    // Sprites del armadillo. Las que tienen [4] van por direccion:
    // 0 = abajo, 1 = arriba, 2 = izquierda, 3 = derecha
    std::vector<QPixmap> armadilloCaminata[4];
    std::vector<QPixmap> armadilloEnrollandose[4];
    std::vector<QPixmap> armadilloRodando[4];
    std::vector<QPixmap> armadilloGirando;
    std::vector<QPixmap> armadilloChoque;
    std::vector<QPixmap> armadilloAturdido;
    std::vector<QPixmap> armadilloMuerte;
    void cargarSpritesArmadillo();

    // Animaciones de enemigos que murieron
    std::vector<QGraphicsPixmapItem*> figurasMuertes;
    std::vector<int> cuadrosMuertes;
    std::vector<int> tiposMuertes;
    void actualizarMuertesGraficas();

    // Una figura por cada mono vivo
    std::vector<QGraphicsPixmapItem*> figurasMonos;
    void actualizarMonosGraficos();

    // Sprites del mono: 0 = abajo, 1 = arriba, 2 = izquierda, 3 = derecha
    std::vector<QPixmap> monoCaminata[4];
    std::vector<QPixmap> monoLanzando[4];
    std::vector<QPixmap> monoMuerte;
    void cargarSpritesMono();

    //--------------------------------------------------- Power-ups --------------------------------//
    // Una figura por cada power-up y por cada disparo
    std::vector<QGraphicsPixmapItem*> figurasBeneficios;
    std::vector<QGraphicsPixmapItem*> figurasDisparos;

    // Sprites de los power-ups y del proyectil
    std::vector<QPixmap> spritesSuero;
    std::vector<QPixmap> spritesPistola;
    std::vector<QPixmap> spritesProyectil[4];   // 0 abajo, 1 arriba, 2 izquierda, 3 derecha
    void cargarSpritesPoderes();

    void actualizarBeneficiosGraficos();
    void actualizarDisparosGraficos();

    // Muestra cuanto le queda a cada power-up
    // Cajitas del costado izquierdo (mismo estilo del nivel 1)
    QGraphicsRectItem *fondoSuero;
    QGraphicsTextItem *textoSuero;
    QGraphicsRectItem *fondoPistola;
    QGraphicsTextItem *textoPistola;
    QGraphicsRectItem *fondoAnuncio;
    QGraphicsTextItem *textoAnuncio;
    int cuadrosAnuncio;    // cuadros que le quedan al anuncio de la pistola
    bool teniaPistola;     // para saber el momento en que la recoge

    QGraphicsTextItem *crearCajita(float x, float y, float ancho, float alto,
                                   QGraphicsRectItem *&fondo);
    void actualizarTextoPoderes();
    // Cuenta los cuadros del juego (para hacer parpadear cosas)
    int contadorCuadros;

    //-------------------------------------------------- Interaccion Teclado -------------------------//
    bool arribaPresionada;
    bool abajoPresionada;
    bool izquierdaPresionada;
    bool derechaPresionada;

    void actualizarJuego();

    //--------------------------------------------------- Pausa ----------------------------------//
    bool partidaPausada;
    bool partidaTerminada;
    QGraphicsRectItem *fondoPausa;
    QGraphicsTextItem *textoPausa;

    // Botones del menu de pausa
    QGraphicsProxyWidget *botonContinuar;
    QGraphicsProxyWidget *botonSalirMenu;
    void alternarPausa();
    void finalizarPartida();

    //--------------------------------------------------- Sonido ----------------------------------//
    // Musica de fondo (igual que en el nivel 1)
    QMediaPlayer *musicaFondo;
    QAudioOutput *salidaAudio;

    // Efectos de sonido (los mismos archivos del nivel 1)
    QSoundEffect *sonidoExplosion;
    QSoundEffect *sonidoDano;
    QSoundEffect *sonidoBeneficio;
    QSoundEffect *sonidoVictoria;
    QSoundEffect *sonidoAlerta;
    QSoundEffect *sonidoMuerteNiebla;
    QSoundEffect *sonidoMuerteMono;
    QSoundEffect *sonidoPuerta;
    QSoundEffect *sonidoDisparo;
    bool puertaEstabaAbierta;   // para que suene solo cuando se abre
    bool habiaAlerta;   // para que la alerta suene solo al empezar

    QSoundEffect *cargarEfecto(const QString &ruta, float volumen);
    void actualizarSonidos();

public:
    VistaNivel2(bool dificultad = false);

protected:
    void keyPressEvent(QKeyEvent *evento);
    void keyReleaseEvent(QKeyEvent *evento);

signals:
    // Le avisa al MainWindow que hay que volver al menu
    void solicitarMenuPrincipal();
};

#endif // VISTANIVEL2_H