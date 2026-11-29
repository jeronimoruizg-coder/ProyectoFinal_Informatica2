#include "vistanivel2.h"
#include <QBrush>
#include <QPen>
#include <QFont>
#include <QString>

VistaNivel2::VistaNivel2(bool dificultad): nivel(dificultad)
{
    arribaPresionada = false;
    abajoPresionada = false;
    izquierdaPresionada = false;
    derechaPresionada = false;
    partidaPausada = false;
    partidaTerminada = false;
    contadorCuadros = 0;
    cuadrosDisparo = 0;
    cuadrosEmpujado = 0;
    estabaEmpujado = false;
    animacionEmpujado = nullptr;
    cuadrosMuerte = -1;

    escena = new QGraphicsScene(this);
    escena->setSceneRect(0, 0, 1280, 720);
    setScene(escena);
    escena->setBackgroundBrush(QBrush(QColor(30, 30, 40)));

    // Dexter ahora es una imagen; empieza vacia hasta cargar los sprites
    figuraDexter = escena->addPixmap(QPixmap());
    figuraDexter->setZValue(10);

    // Igual que en el nivel 1: si falta una imagen avisamos cual es
    spritesCargados = false;
    try
    {
        // Fondo del nivel 2 (igual que el del nivel 1, detras de todo)
        QPixmap fondo(":/escenarios/fondo_nivel2.png");
        if (fondo.isNull())
        {
            throw std::runtime_error("No se pudo cargar el escenario del nivel 2");
        }

        QGraphicsPixmapItem *figuraFondo = escena->addPixmap(fondo);
        figuraFondo->setPos(0, 0);
        figuraFondo->setZValue(-100);

        cargarSpritesMapa();
        cargarSpritesDexter();
        cargarSpritesBomba();
        cargarSpritesArmadillo();
        cargarSpritesNiebla();
        cargarSpritesMono();
        cargarSpritesPoderes();
        spritesCargados = true;
    }
    catch (const std::runtime_error &error)
    {
        QMessageBox::critical(this, "Error de recursos", error.what());
    }

    // El mapa se crea despues de cargar los sprites
    crearMapa();
    actualizarMapaGrafico();

    actualizarDexter();

    // Contador de vidas, en cajita como en el nivel 1
    QGraphicsRectItem *fondoVidas;
    textoVidas = crearCajita(20, 20, 245, 54, fondoVidas);
    actualizarContadorVidas();

    // Cajitas de los power-ups: solo se ven cuando estan activos
    textoSuero = crearCajita(20, 84, 245, 54, fondoSuero);
    textoPistola = crearCajita(20, 148, 245, 84, fondoPistola);

    // Anuncio que sale al recoger la pistola
    textoAnuncio = crearCajita(20, 242, 245, 110, fondoAnuncio);
    textoAnuncio->setFont(QFont("Consolas", 13, QFont::Bold));
    textoAnuncio->setPlainText("¡Pistola de veneno!\nPresiona J para\ndisparar.\nTienes 5 disparos.");

    fondoSuero->hide();
    textoSuero->hide();
    fondoPistola->hide();
    textoPistola->hide();
    fondoAnuncio->hide();
    textoAnuncio->hide();

    cuadrosAnuncio = 0;
    teniaPistola = false;

    // Detalles de la vista
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFrameShape(QFrame::NoFrame);
    setFixedSize(1280, 720);

    // Fondo del menu de pausa (mismo estilo del nivel 1)
    fondoPausa = escena->addRect(340, 210, 600, 280,
                                 QPen(QColor(140, 170, 112), 3),
                                 QBrush(QColor(38, 59, 52)));
    fondoPausa->setZValue(30);
    fondoPausa->hide();

    textoPausa = escena->addText("PARTIDA PAUSADA");
    textoPausa->setFont(QFont("Consolas", 28, QFont::Bold));
    textoPausa->setDefaultTextColor(QColor(255, 245, 217));
    textoPausa->setPos((1280 - textoPausa->boundingRect().width()) / 2, 230);
    textoPausa->setZValue(31);
    textoPausa->hide();

    // Boton para seguir jugando
    QPushButton *continuar = new QPushButton("CONTINUAR JUGANDO");
    continuar->setFixedSize(360, 50);
    continuar->setFont(QFont("Consolas", 14, QFont::Bold));

    botonContinuar = escena->addWidget(continuar);
    botonContinuar->setPos(460, 315);
    botonContinuar->setZValue(31);
    botonContinuar->hide();

    // Boton para volver al menu
    QPushButton *salir = new QPushButton("SALIR AL MENU PRINCIPAL");
    salir->setFixedSize(360, 50);
    salir->setFont(QFont("Consolas", 14, QFont::Bold));

    botonSalirMenu = escena->addWidget(salir);
    botonSalirMenu->setPos(460, 390);
    botonSalirMenu->setZValue(31);
    botonSalirMenu->hide();

    // Al hacer clic: continuar quita la pausa, salir avisa al MainWindow
    connect(continuar, &QPushButton::clicked, this, &VistaNivel2::alternarPausa);
    connect(salir, &QPushButton::clicked, this, &VistaNivel2::solicitarMenuPrincipal);

    // Musica del nivel: se repite sin parar
    musicaFondo = new QMediaPlayer(this);
    salidaAudio = new QAudioOutput(this);
    musicaFondo->setAudioOutput(salidaAudio);
    salidaAudio->setVolume(0.25);
    musicaFondo->setSource(QUrl("qrc:/audios/musica_nivel2.wav"));
    musicaFondo->setLoops(QMediaPlayer::Infinite);
    musicaFondo->play();

    // Efectos de sonido
    sonidoExplosion = cargarEfecto("qrc:/audios/explosion.wav", 0.35);
    sonidoDano = cargarEfecto("qrc:/audios/dano.wav", 0.4);
    sonidoBeneficio = cargarEfecto("qrc:/audios/beneficio.wav", 0.35);
    sonidoVictoria = cargarEfecto("qrc:/audios/victoria.wav", 0.5);
    sonidoAlerta = cargarEfecto("qrc:/audios/alerta_jabali.wav", 0.3);
    sonidoMuerteNiebla = cargarEfecto("qrc:/audios/muerte_niebla.wav", 0.35);
    sonidoMuerteMono = cargarEfecto("qrc:/audios/muerte_mono.wav", 0.35);
    sonidoPuerta = cargarEfecto("qrc:/audios/puerta_abierta.wav", 0.4);
    sonidoDisparo = cargarEfecto("qrc:/audios/disparo.wav", 0.35);
    habiaAlerta = false;
    puertaEstabaAbierta = false;

    // Temporizador del juego
    temporizador = new QTimer(this);
    connect(temporizador, &QTimer::timeout, this, &VistaNivel2::actualizarJuego);
    temporizador->start(16);
}

//--------------------------------------------------- Mapa -------------------------------------//

void VistaNivel2::crearMapa()
{
    int tam = Mapa::TAM_CASILLA;
    Mapa &mapa = nivel.getMapa();

    for (int f = 0; f < Mapa::FILAS; f++)
    {
        for (int c = 0; c < Mapa::COLUMNAS; c++)
        {
            // Capa 1: piso. Alternamos las 3 variaciones con una cuenta
            // que siempre da lo mismo para la misma casilla
            figurasPiso[f][c] = escena->addPixmap(QPixmap());
            figurasPiso[f][c]->setPos(MARGEN_X + c * tam, MARGEN_Y + f * tam);
            figurasPiso[f][c]->setZValue(0);

            if (spritesCargados)
            {
                figurasPiso[f][c]->setPixmap(spritesPiso[(f * 7 + c * 3) % 3]);
            }

            // Capa 2: paredes y puerta (la imagen se pone en actualizarMapaGrafico)
            figurasCasillas[f][c] = escena->addPixmap(QPixmap());
            figurasCasillas[f][c]->setPos(MARGEN_X + c * tam, MARGEN_Y + f * tam);
            figurasCasillas[f][c]->setZValue(1);

            tipoAnterior[f][c] = mapa.getCasilla(f, c);
            cuadrosRompiendose[f][c] = 0;
        }
    }
}

// Revisa cada casilla del mapa y le pone la imagen que toca:
// roca, caja, puerta (roja o verde) o nada si es pasillo.
// Si una caja se acaba de romper, muestra la animacion de las astillas
void VistaNivel2::actualizarMapaGrafico()
{
    if (!spritesCargados)
    {
        return;
    }

    Mapa &mapa = nivel.getMapa();

    for (int f = 0; f < Mapa::FILAS; f++)
    {
        for (int c = 0; c < Mapa::COLUMNAS; c++)
        {
            int tipo = mapa.getCasilla(f, c);
            QGraphicsPixmapItem *figura = figurasCasillas[f][c];

            // Si antes era caja y ahora es pasillo, se acaba de romper
            if (tipoAnterior[f][c] == Mapa::PARED_ROMPIBLE && tipo == Mapa::PASILLO)
            {
                cuadrosRompiendose[f][c] = 25;   // 5 fotogramas x 5 cuadros
            }
            tipoAnterior[f][c] = tipo;

            if (cuadrosRompiendose[f][c] > 0)
            {
                // Caja rompiendose: avanza un fotograma cada 5 cuadros
                int fotograma = (25 - cuadrosRompiendose[f][c]) / 5;
                figura->setPixmap(spritesRompiendose[fotograma]);
                figura->show();
                cuadrosRompiendose[f][c]--;
            }
            else if (tipo == Mapa::PARED_FIJA)
            {
                figura->setPixmap(spritesParedFija[0]);
                figura->show();
            }
            else if (tipo == Mapa::PARED_ROMPIBLE)
            {
                figura->setPixmap(spritesParedRompible[0]);
                figura->show();
            }
            else if (tipo == Mapa::PUERTA)
            {
                // Luz roja si esta cerrada, verde si ya se abrio
                if (mapa.estaPuertaAbierta())
                {
                    figura->setPixmap(spritesPuertaAbierta[0]);
                }
                else
                {
                    figura->setPixmap(spritesPuertaCerrada[0]);
                }
                figura->show();
            }
            else
            {
                // Pasillo: solo se ve el piso de abajo
                figura->hide();
            }
        }
    }
}

QColor VistaNivel2::colorCasilla(int tipo)
{
    if (tipo == Mapa::PARED_FIJA)
    {
        return QColor(70, 70, 70);
    }
    if (tipo == Mapa::PARED_ROMPIBLE)
    {
        return QColor(150, 100, 50);
    }
    if (tipo == Mapa::PUERTA)
    {
        if (nivel.getMapa().estaPuertaAbierta())
        {
            return QColor(40, 170, 60);
        }
        return QColor(200, 40, 40);
    }
    return QColor(200, 200, 200);   // pasillo
}

//--------------------------------------------------- Dexter -----------------------------------//

void VistaNivel2::actualizarDexter()
{
    Dexter &dexter = nivel.getDexter();

    // Si no se pudieron cargar las imagenes no hay nada que dibujar
    if (!spritesCargados)
    {
        return;
    }

    bool seMueve = arribaPresionada || abajoPresionada ||
                   izquierdaPresionada || derechaPresionada;

    // Escogemos las animaciones de la direccion en la que mira
    const std::vector<QPixmap> *caminata = &caminataAbajo;
    const std::vector<QPixmap> *reposo = &reposoAbajo;
    const std::vector<QPixmap> *disparo = &disparoAbajo;
    const std::vector<QPixmap> *muerte = &muerteAbajo;

    if (dexter.getMirandoY() < 0)
    {
        caminata = &caminataArriba;
        reposo = &reposoArriba;
        disparo = &disparoArriba;
        muerte = &muerteArriba;
    }
    else if (dexter.getMirandoX() < 0)
    {
        caminata = &caminataIzquierda;
        reposo = &reposoIzquierda;
        disparo = &disparoIzquierda;
        muerte = &muerteIzquierda;
    }
    else if (dexter.getMirandoX() > 0)
    {
        caminata = &caminataDerecha;
        reposo = &reposoDerecha;
        disparo = &disparoDerecha;
        muerte = &muerteDerecha;
    }

    // Detectamos el momento del golpe: antes no tenia impulso y ahora si
    bool empujadoAhora = dexter.getImpulsoX() != 0 || dexter.getImpulsoY() != 0;

    if (empujadoAhora && !estabaEmpujado)
    {
        cuadrosEmpujado = 36;   // 6 fotogramas x 6 cuadros cada uno

        // Dexter queda mirando hacia el armadillo, contrario al empujon
        if (dexter.getImpulsoX() < 0)
        {
            animacionEmpujado = &empujadoDerecha;
        }
        else if (dexter.getImpulsoX() > 0)
        {
            animacionEmpujado = &empujadoIzquierda;
        }
        else if (dexter.getImpulsoY() < 0)
        {
            animacionEmpujado = &empujadoAbajo;
        }
        else
        {
            animacionEmpujado = &empujadoArriba;
        }
    }
    estabaEmpujado = empujadoAhora;

    // Prioridad: muerte > empujado > disparando > caminando > quieto
    int fotograma;
    if (cuadrosMuerte >= 0)
    {
        // Un fotograma cada 8 cuadros; al final se queda en el ultimo (tendido)
        fotograma = (48 - cuadrosMuerte) / 8;
        if (fotograma > 5)
        {
            fotograma = 5;
        }
        figuraDexter->setPixmap((*muerte)[fotograma]);

        if (cuadrosMuerte > 0)
        {
            cuadrosMuerte--;
        }
    }
    else if (cuadrosEmpujado > 0 && animacionEmpujado != nullptr)
    {
        // Avanza un fotograma cada 6 cuadros, de 0 a 5
        fotograma = (36 - cuadrosEmpujado) / 6;
        figuraDexter->setPixmap((*animacionEmpujado)[fotograma]);
        cuadrosEmpujado--;
    }
    else if (cuadrosDisparo > 0)
    {
        // Avanza un fotograma cada 4 cuadros, de 0 a 5
        fotograma = (24 - cuadrosDisparo) / 4;
        figuraDexter->setPixmap((*disparo)[fotograma]);
        cuadrosDisparo--;
    }
    else if (seMueve)
    {
        fotograma = (contadorCuadros / 6) % caminata->size();
        figuraDexter->setPixmap((*caminata)[fotograma]);
    }
    else
    {
        fotograma = (contadorCuadros / 12) % reposo->size();
        figuraDexter->setPixmap((*reposo)[fotograma]);
    }

    // La imagen mide 80x80 pero Dexter ocupa el centro.
    // La centramos sobre el cuerpo fisico de Dexter (36x36)
    float centroX = dexter.getX() + dexter.getAncho() / 2;
    float centroY = dexter.getY() + dexter.getAlto() / 2;
    figuraDexter->setPos(MARGEN_X + centroX - 41, MARGEN_Y + centroY - 45);

    // Mientras es invulnerable parpadea; muerto ya no parpadea
    figuraDexter->setVisible(cuadrosMuerte >= 0 || !dexter.debeTitilarRojo());
}

void VistaNivel2::actualizarContadorVidas()
{
    QString nuevoTexto = "Vidas: " + QString::number(nivel.getDexter().getVidas()) + " / 3";

    // Solo cambiamos el texto cuando cambia el numero
    if (textoVidas->toPlainText() != nuevoTexto)
    {
        textoVidas->setPlainText(nuevoTexto);
    }
}

//--------------------------------------------------- Bombas -----------------------------------//

void VistaNivel2::actualizarBombasGraficas()
{
    const std::vector<Bomba*> &bombas = nivel.getBombas();
    int tam = Mapa::TAM_CASILLA;

    // Creamos figuras si hay mas bombas que figuras
    while (figurasBombas.size() < bombas.size())
    {
        QGraphicsPixmapItem *figura = escena->addPixmap(QPixmap());
        figura->setZValue(5);
        figurasBombas.push_back(figura);
    }

    // Borramos las figuras que sobran
    while (figurasBombas.size() > bombas.size())
    {
        delete figurasBombas.back();
        figurasBombas.pop_back();
    }

    for (int i = 0; i < (int)bombas.size(); i++)
    {
        // Cuando explota, la bomba ya no se dibuja (se ve el fuego)
        if (bombas[i]->haExplotado() || !spritesCargados)
        {
            figurasBombas[i]->hide();
            continue;
        }

        figurasBombas[i]->show();

        // En el ultimo segundo parpadea (se pone transparente a ratos)
        bool parpadeo = bombas[i]->getTiempoMecha() < 1 &&
                        int(bombas[i]->getTiempoMecha() * 8) % 2 == 0;
        if (parpadeo)
        {
            figurasBombas[i]->setOpacity(0.4);
        }
        else
        {
            figurasBombas[i]->setOpacity(1.0);
        }

        // La semilla del mono va volando desde el mono hasta su casilla
        if (bombas[i]->esSemillaDelMono())
        {
            figurasBombas[i]->setPixmap(spriteSemilla);

            float progreso = bombas[i]->getProgresoVuelo();
            float origenX = bombas[i]->getColumnaOrigen() * tam;
            float origenY = bombas[i]->getFilaOrigen() * tam;
            float destinoX = bombas[i]->getColumna() * tam;
            float destinoY = bombas[i]->getFila() * tam;

            float semillaX = origenX + (destinoX - origenX) * progreso;
            float semillaY = origenY + (destinoY - origenY) * progreso;

            // Arco: sube en la mitad del vuelo y baja al caer
            semillaY = semillaY - 4 * progreso * (1 - progreso) * 30;

            // La imagen mide 32: +8 para centrarla en la casilla de 48
            figurasBombas[i]->setPos(MARGEN_X + semillaX + 8, MARGEN_Y + semillaY + 8);
            continue;
        }

        // Bomba de Dexter: la mecha se acorta segun el tiempo que le queda
        // (la mecha dura 2.5 s y hay 6 fotogramas)
        int fotograma = (int)((2.5 - bombas[i]->getTiempoMecha()) / 2.5 * 6);
        if (fotograma < 0) fotograma = 0;
        if (fotograma > 5) fotograma = 5;

        // La imagen mide 32: la dibujamos 1.5 veces mas grande para que
        // ocupe la casilla de 48, asi que ya no hace falta el +8 para centrarla
        figurasBombas[i]->setPixmap(spritesMecha[fotograma]);
        figurasBombas[i]->setScale(1.5);
        figurasBombas[i]->setPos(MARGEN_X + bombas[i]->getX(),
                                 MARGEN_Y + bombas[i]->getY());
    }
}

void VistaNivel2::actualizarFuegoGrafico()
{
    const std::vector<Bomba*> &bombas = nivel.getBombas();
    int tam = Mapa::TAM_CASILLA;

    // Contamos cuantas casillas con fuego hay en total
    int totalFuego = 0;
    for (int i = 0; i < (int)bombas.size(); i++)
    {
        totalFuego += bombas[i]->getCantidadFuego();
    }

    // Ajustamos la cantidad de figuras de fuego
    while ((int)figurasFuego.size() < totalFuego)
    {
        QGraphicsPixmapItem *figura = escena->addPixmap(QPixmap());
        figura->setZValue(6);
        figurasFuego.push_back(figura);
    }

    while ((int)figurasFuego.size() > totalFuego)
    {
        delete figurasFuego.back();
        figurasFuego.pop_back();
    }

    if (!spritesCargados)
    {
        return;
    }

    int indice = 0;
    for (int i = 0; i < (int)bombas.size(); i++)
    {
        Bomba *bomba = bombas[i];

        // La bomba tiene 8 fotogramas de explosion y los sprites 5
        int fotograma = bomba->getFotogramaExplosion() * 5 / 8;

        for (int k = 0; k < bomba->getCantidadFuego(); k++)
        {
            int f = bomba->getFilaFuego(k);
            int c = bomba->getColumnaFuego(k);

            // Que pieza toca: centro, tramo o punta
            const std::vector<QPixmap> *pieza = &fuegoCentro;
            int distanciaFila = f - bomba->getFila();
            int distanciaColumna = c - bomba->getColumna();

            if (distanciaColumna != 0)
            {
                // Brazo horizontal: si sigue habiendo fuego mas alla es tramo, si no es punta
                int paso = 1;
                if (distanciaColumna < 0) paso = -1;

                if (bomba->hayFuegoEn(f, c + paso))
                {
                    pieza = &fuegoHorizontal;
                }
                else if (paso > 0)
                {
                    pieza = &puntaDerecha;
                }
                else
                {
                    pieza = &puntaIzquierda;
                }
            }
            else if (distanciaFila != 0)
            {
                // Brazo vertical, igual que el horizontal
                int paso = 1;
                if (distanciaFila < 0) paso = -1;

                if (bomba->hayFuegoEn(f + paso, c))
                {
                    pieza = &fuegoVertical;
                }
                else if (paso > 0)
                {
                    pieza = &puntaAbajo;
                }
                else
                {
                    pieza = &puntaArriba;
                }
            }

            figurasFuego[indice]->setPixmap((*pieza)[fotograma]);
            figurasFuego[indice]->setPos(MARGEN_X + c * tam, MARGEN_Y + f * tam);
            indice++;
        }
    }
}

//--------------------------------------------------- Enemigos ---------------------------------//

void VistaNivel2::actualizarNieblasGraficas()
{
    const std::vector<Niebla*> &nieblas = nivel.getNieblas();

    // Mismo truco que con las bombas: una figura por niebla
    while (figurasNieblas.size() < nieblas.size())
    {
        QGraphicsPixmapItem *figura = escena->addPixmap(QPixmap());
        figura->setZValue(8);
        figura->setOpacity(0.85);   // un poco transparente, es niebla
        figurasNieblas.push_back(figura);
    }

    while (figurasNieblas.size() > nieblas.size())
    {
        delete figurasNieblas.back();
        figurasNieblas.pop_back();
    }

    if (!spritesCargados)
    {
        return;
    }

    for (int i = 0; i < (int)nieblas.size(); i++)
    {
        Niebla *niebla = nieblas[i];

        // Hacia donde va: 0 abajo, 1 arriba, 2 izquierda, 3 derecha
        int direccion;
        if (niebla->esHorizontal())
        {
            direccion = (niebla->getDireccion() > 0) ? 3 : 2;
        }
        else
        {
            direccion = (niebla->getDireccion() > 0) ? 0 : 1;
        }

        // Ondula despacio: cambia de fotograma cada 8 cuadros
        figurasNieblas[i]->setPixmap(nieblaFlotando[direccion][(contadorCuadros / 8) % 6]);

        // La imagen mide 80x80: la centramos sobre la niebla (40x40)
        float centroX = niebla->getX() + niebla->getAncho() / 2;
        float centroY = niebla->getY() + niebla->getAlto() / 2;
        figurasNieblas[i]->setPos(MARGEN_X + centroX - 40, MARGEN_Y + centroY - 40);
    }
}

void VistaNivel2::actualizarArmadillosGraficos()
{
    const std::vector<Armadillo*> &armadillos = nivel.getArmadillos();

    // Una figura por armadillo
    while (figurasArmadillos.size() < armadillos.size())
    {
        QGraphicsPixmapItem *figura = escena->addPixmap(QPixmap());
        figura->setZValue(9);
        figurasArmadillos.push_back(figura);
    }

    while (figurasArmadillos.size() > armadillos.size())
    {
        delete figurasArmadillos.back();
        figurasArmadillos.pop_back();
    }

    if (!spritesCargados)
    {
        return;
    }

    for (int i = 0; i < (int)armadillos.size(); i++)
    {
        Armadillo *armadillo = armadillos[i];

        // Hacia donde va: 0 abajo, 1 arriba, 2 izquierda, 3 derecha
        int direccion = 0;
        if (armadillo->getDirFila() < 0) direccion = 1;
        else if (armadillo->getDirColumna() < 0) direccion = 2;
        else if (armadillo->getDirColumna() > 0) direccion = 3;

        QPixmap imagen;

        if (armadillo->estaPreparando())
        {
            // Primero se enrolla y despues gira sobre su eje (dura 0.6 s)
            float transcurrido = 0.6 - armadillo->getTiempoEstado();
            if (transcurrido < 0.24)
            {
                int fotograma = transcurrido / 0.06;
                if (fotograma > 3) fotograma = 3;
                imagen = armadilloEnrollandose[direccion][fotograma];
            }
            else
            {
                imagen = armadilloGirando[(contadorCuadros / 3) % 4];
            }
        }
        else if (armadillo->estaEmbistiendo())
        {
            imagen = armadilloRodando[direccion][(contadorCuadros / 3) % 4];
        }
        else if (armadillo->estaAturdido())
        {
            // Primero el golpe y despues mareado con estrellas (dura 1 s)
            float transcurrido = 1.0 - armadillo->getTiempoEstado();
            if (transcurrido < 0.24)
            {
                int fotograma = transcurrido / 0.08;
                if (fotograma > 2) fotograma = 2;
                imagen = armadilloChoque[fotograma];
            }
            else
            {
                imagen = armadilloAturdido[(contadorCuadros / 8) % 4];
            }
        }
        else
        {
            imagen = armadilloCaminata[direccion][(contadorCuadros / 6) % 6];
        }

        figurasArmadillos[i]->setPixmap(imagen);

        // La imagen mide 80x80: la centramos sobre el armadillo (40x40)
        float centroX = armadillo->getX() + armadillo->getAncho() / 2;
        float centroY = armadillo->getY() + armadillo->getAlto() / 2;
        figurasArmadillos[i]->setPos(MARGEN_X + centroX - 40, MARGEN_Y + centroY - 40);
    }
}


void VistaNivel2::actualizarMonosGraficos()
{
    const std::vector<Mono*> &monos = nivel.getMonos();

    // Una figura por mono
    while (figurasMonos.size() < monos.size())
    {
        QGraphicsPixmapItem *figura = escena->addPixmap(QPixmap());
        figura->setZValue(9);

        // Las imagenes del mono vienen grandes: lo dibujamos a la mitad
        // con escalado suave para que no se vea pixelado de mas
        figura->setTransformationMode(Qt::SmoothTransformation);
        figura->setScale(0.5);

        figurasMonos.push_back(figura);
    }

    while (figurasMonos.size() > monos.size())
    {
        delete figurasMonos.back();
        figurasMonos.pop_back();
    }

    if (!spritesCargados)
    {
        return;
    }

    for (int i = 0; i < (int)monos.size(); i++)
    {
        Mono *mono = monos[i];

        // Si esta lanzando mira hacia la semilla; si no, hacia donde camina
        int dirFila = mono->getDirFila();
        int dirColumna = mono->getDirColumna();
        if (mono->estaLanzando())
        {
            dirFila = mono->getDirLanzamientoFila();
            dirColumna = mono->getDirLanzamientoColumna();
        }

        // 0 abajo, 1 arriba, 2 izquierda, 3 derecha
        int direccion = 0;
        if (dirFila < 0) direccion = 1;
        else if (dirColumna < 0) direccion = 2;
        else if (dirColumna > 0) direccion = 3;

        if (mono->estaLanzando())
        {
            // El lanzamiento dura 0.32 s: un fotograma cada 0.08 s
            int fotograma = (0.32 - mono->getTiempoLanzando()) / 0.08;
            if (fotograma < 0) fotograma = 0;
            if (fotograma > 3) fotograma = 3;
            figurasMonos[i]->setPixmap(monoLanzando[direccion][fotograma]);
        }
        else
        {
            figurasMonos[i]->setPixmap(monoCaminata[direccion][(contadorCuadros / 6) % 6]);
        }

        // La imagen (80x80) se ve de 40x40 por la escala: la centramos
        float centroX = mono->getX() + mono->getAncho() / 2;
        float centroY = mono->getY() + mono->getAlto() / 2;
        figurasMonos[i]->setPos(MARGEN_X + centroX - 20, MARGEN_Y + centroY - 20);
    }
}

//-------------------------------------------------- Juego y teclado -------------------------//

void VistaNivel2::actualizarJuego()
{
    if (partidaTerminada)
    {
        return;
    }

        contadorCuadros++;

    // Convertimos las teclas presionadas en una direccion
    int dirX = 0;
    int dirY = 0;

    if (izquierdaPresionada) dirX--;
    if (derechaPresionada) dirX++;
    if (arribaPresionada) dirY--;
    if (abajoPresionada) dirY++;

    // La logica avanza y luego dibujamos lo que quedo
    nivel.actualizar(dirX, dirY, 0.016);

    actualizarSonidos();

    actualizarMapaGrafico();
    actualizarDexter();
    actualizarBombasGraficas();
    actualizarFuegoGrafico();
    actualizarNieblasGraficas();
    actualizarArmadillosGraficos();
    actualizarMuertesGraficas();
    actualizarMonosGraficos();
    actualizarBeneficiosGraficos();
    actualizarDisparosGraficos();
    actualizarContadorVidas();
    actualizarTextoPoderes();

    if (nivel.haGanado())
    {
        finalizarPartida();
    }
    else if (nivel.haPerdido())
    {
        // Primero se ve a Dexter cayendo y despues sale el mensaje
        if (cuadrosMuerte < 0)
        {
            cuadrosMuerte = 48;   // 6 fotogramas x 8 cuadros
        }
        else if (cuadrosMuerte == 0)
        {
            finalizarPartida();
        }
    }
}

void VistaNivel2::keyPressEvent(QKeyEvent *evento)
{
    // Ignoramos las repeticiones automaticas del teclado
    if (evento->isAutoRepeat() || partidaTerminada)
    {
        return;
    }

    if (evento->key() == Qt::Key_Escape)
    {
        alternarPausa();
        return;
    }

    if (partidaPausada)
    {
        return;
    }

    if (evento->key() == Qt::Key_W) arribaPresionada = true;
    else if (evento->key() == Qt::Key_S) abajoPresionada = true;
    else if (evento->key() == Qt::Key_A) izquierdaPresionada = true;
    else if (evento->key() == Qt::Key_D) derechaPresionada = true;
    else if (evento->key() == Qt::Key_Space) nivel.ponerBomba();
    else if (evento->key() == Qt::Key_J)
    {
        // Si de verdad salio un disparo, Dexter hace la animacion
        int disparosAntes = nivel.getDisparos().size();
        nivel.disparar();

        if ((int)nivel.getDisparos().size() > disparosAntes)
        {
            cuadrosDisparo = 24;   // 6 fotogramas x 4 cuadros cada uno
            sonidoDisparo->play();
        }
    }
    else QGraphicsView::keyPressEvent(evento);
}

void VistaNivel2::keyReleaseEvent(QKeyEvent *evento)
{
    if (evento->isAutoRepeat())
    {
        return;
    }

    if (evento->key() == Qt::Key_W) arribaPresionada = false;
    else if (evento->key() == Qt::Key_S) abajoPresionada = false;
    else if (evento->key() == Qt::Key_A) izquierdaPresionada = false;
    else if (evento->key() == Qt::Key_D) derechaPresionada = false;
    else QGraphicsView::keyReleaseEvent(evento);
}

//--------------------------------------------------- Pausa ----------------------------------//

void VistaNivel2::alternarPausa()
{
    // No se puede pausar una partida que ya termino
    if (partidaTerminada)
    {
        return;
    }

    partidaPausada = !partidaPausada;

    // Soltamos las teclas para que Dexter no siga caminando solo
    arribaPresionada = false;
    abajoPresionada = false;
    izquierdaPresionada = false;
    derechaPresionada = false;

    if (partidaPausada)
    {
        temporizador->stop();
        musicaFondo->pause();
        sonidoAlerta->stop();
        fondoPausa->show();
        textoPausa->show();
        botonContinuar->show();
        botonSalirMenu->show();
    }
    else
    {
        fondoPausa->hide();
        textoPausa->hide();
        botonContinuar->hide();
        botonSalirMenu->hide();

        // Al hacer clic en el boton, el foco se va al boton;
        // lo devolvemos a la vista para que el teclado funcione
        setFocus();

        temporizador->start(16);
        musicaFondo->play();
    }
}

void VistaNivel2::finalizarPartida()
{
    if (partidaTerminada)
    {
        return;
    }

    partidaTerminada = true;
    temporizador->stop();

    musicaFondo->stop();
    sonidoAlerta->stop();

    // Si gano suena la musica de victoria
    if (nivel.haGanado())
    {
        sonidoVictoria->play();
    }

    // Mismo estilo de mensaje que el nivel 1
    escena->addRect(340, 210, 600, 280,
                    QPen(QColor(140, 170, 112), 3),
                    QBrush(QColor(38, 59, 52)))->setZValue(30);

    // El mensaje depende de como termino la partida
    QString resultado = "¡HAS PERDIDO!";
    if (nivel.haGanado())
    {
        resultado = "¡VICTORIA!";
    }

    QGraphicsTextItem *mensaje = escena->addText(resultado);
    mensaje->setFont(QFont("Consolas", 28, QFont::Bold));
    mensaje->setDefaultTextColor(QColor(255, 245, 217));
    mensaje->setPos((1280 - mensaje->boundingRect().width()) / 2, 260);
    mensaje->setZValue(31);

    // Boton para volver al menu principal
    QPushButton *regresar = new QPushButton("VOLVER AL MENU PRINCIPAL");
    regresar->setFixedSize(360, 50);
    regresar->setFont(QFont("Consolas", 14, QFont::Bold));

    QGraphicsProxyWidget *botonRegresar = escena->addWidget(regresar);
    botonRegresar->setPos(460, 390);
    botonRegresar->setZValue(31);

    connect(regresar, &QPushButton::clicked, this, &VistaNivel2::solicitarMenuPrincipal);
}

//--------------------------------------------------- Power-ups ----------------------------------//

void VistaNivel2::actualizarBeneficiosGraficos()
{
    const std::vector<Beneficios*> &beneficios = nivel.getBeneficios();

    // Una figura por power-up, igual que con las bombas
    while (figurasBeneficios.size() < beneficios.size())
    {
        QGraphicsPixmapItem *figura = escena->addPixmap(QPixmap());
        figura->setZValue(4);
        figurasBeneficios.push_back(figura);
    }

    while (figurasBeneficios.size() > beneficios.size())
    {
        delete figurasBeneficios.back();
        figurasBeneficios.pop_back();
    }

    for (int i = 0; i < (int)beneficios.size(); i++)
    {
        // Mientras la caja lo tape no se dibuja
        if (beneficios[i]->estaOculto() || !spritesCargados)
        {
            figurasBeneficios[i]->hide();
            continue;
        }

        figurasBeneficios[i]->show();

        // Brilla y flota: cambia de fotograma cada 8 cuadros
        int fotograma = (contadorCuadros / 8) % 4;
        if (beneficios[i]->getTipo() == Beneficios::SUERO)
        {
            figurasBeneficios[i]->setPixmap(spritesSuero[fotograma]);
        }
        else
        {
            figurasBeneficios[i]->setPixmap(spritesPistola[fotograma]);
        }

        // La imagen mide 48x48 (una casilla): la centramos sobre el power-up
        float centroX = beneficios[i]->getX() + beneficios[i]->getAncho() / 2;
        float centroY = beneficios[i]->getY() + beneficios[i]->getAlto() / 2;
        figurasBeneficios[i]->setPos(MARGEN_X + centroX - 24, MARGEN_Y + centroY - 24);
    }
}

void VistaNivel2::actualizarDisparosGraficos()
{
    const std::vector<DisparoVeneno*> &disparos = nivel.getDisparos();

    while (figurasDisparos.size() < disparos.size())
    {
        QGraphicsPixmapItem *figura = escena->addPixmap(QPixmap());
        figura->setZValue(11);
        figurasDisparos.push_back(figura);
    }

    while (figurasDisparos.size() > disparos.size())
    {
        delete figurasDisparos.back();
        figurasDisparos.pop_back();
    }

    if (!spritesCargados)
    {
        return;
    }

    for (int i = 0; i < (int)disparos.size(); i++)
    {
        // Hacia donde va: 0 abajo, 1 arriba, 2 izquierda, 3 derecha
        int direccion = 0;
        if (disparos[i]->getDirY() < 0) direccion = 1;
        else if (disparos[i]->getDirX() < 0) direccion = 2;
        else if (disparos[i]->getDirX() > 0) direccion = 3;

        figurasDisparos[i]->setPixmap(spritesProyectil[direccion][(contadorCuadros / 4) % 4]);

        // La imagen mide 24x24: la centramos sobre el disparo
        float centroX = disparos[i]->getX() + disparos[i]->getAncho() / 2;
        float centroY = disparos[i]->getY() + disparos[i]->getAlto() / 2;
        figurasDisparos[i]->setPos(MARGEN_X + centroX - 12, MARGEN_Y + centroY - 12);
    }
}

// Crea una cajita con el mismo estilo de los contadores del nivel 1
// y devuelve el texto que va adentro
QGraphicsTextItem *VistaNivel2::crearCajita(float x, float y, float ancho, float alto,
                                            QGraphicsRectItem *&fondo)
{
    fondo = escena->addRect(x, y, ancho, alto,
                            QPen(QColor(140, 170, 112), 2),
                            QBrush(QColor(38, 59, 52)));
    fondo->setZValue(20);

    QGraphicsTextItem *texto = escena->addText("");
    texto->setFont(QFont("Consolas", 16, QFont::Bold));
    texto->setDefaultTextColor(QColor(255, 245, 217));
    texto->setPos(x + 10, y + 10);
    texto->setZValue(21);

    return texto;
}

void VistaNivel2::actualizarTextoPoderes()
{
    Dexter &dexter = nivel.getDexter();

    // Suero: solo se ve mientras dura (segundos sin decimales)
    if (dexter.getTiempoSuero() > 0)
    {
        QString nuevoTexto = "Suero: " + QString::number((int)dexter.getTiempoSuero() + 1) + " s";
        if (textoSuero->toPlainText() != nuevoTexto)
        {
            textoSuero->setPlainText(nuevoTexto);
        }
        fondoSuero->show();
        textoSuero->show();
    }
    else
    {
        fondoSuero->hide();
        textoSuero->hide();
    }

    // Pistola: tiempo que le queda y disparos restantes
    if (dexter.tienePistola())
    {
        // Si antes no tenia pistola, la acaba de recoger: mostramos el anuncio 4 s
        if (!teniaPistola)
        {
            cuadrosAnuncio = 500;   // unos 8 segundos
        }

        QString nuevoTexto = "Pistola (J): " + QString::number((int)dexter.getTiempoPistola() + 1) +
                             " s\nDisparos: " + QString::number(dexter.getDisparosRestantes()) + " / 5";
        if (textoPistola->toPlainText() != nuevoTexto)
        {
            textoPistola->setPlainText(nuevoTexto);
        }
        fondoPistola->show();
        textoPistola->show();
    }
    else
    {
        fondoPistola->hide();
        textoPistola->hide();
        cuadrosAnuncio = 0;   // si se acaba la pistola, el anuncio tambien
    }
    teniaPistola = dexter.tienePistola();

    // Anuncio de la pistola
    if (cuadrosAnuncio > 0)
    {
        fondoAnuncio->show();
        textoAnuncio->show();
        cuadrosAnuncio--;
    }
    else
    {
        fondoAnuncio->hide();
        textoAnuncio->hide();
    }
}

//--------------------------------------------------- Sprites ----------------------------------//

// Carga los fotogramas prefijo_00.png, prefijo_01.png... en el vector
void VistaNivel2::cargarAnimacion(std::vector<QPixmap> &sprites, QString prefijo, int cantidad)
{
    for (int i = 0; i < cantidad; i++)
    {
        // Numero con dos digitos: 0 -> "00", 1 -> "01"...
        QString nombre = prefijo + "_" + QString::number(i).rightJustified(2, '0') + ".png";

        QPixmap imagen(nombre);
        if (imagen.isNull())
        {
            throw std::runtime_error(("No se pudo cargar: " + nombre).toStdString());
        }
        sprites.push_back(imagen);
    }
}

void VistaNivel2::cargarSpritesDexter()
{
    cargarAnimacion(caminataArriba, ":/sprites/nivel2/dexter/caminata/caminata_arriba", 6);
    cargarAnimacion(caminataAbajo, ":/sprites/nivel2/dexter/caminata/caminata_abajo", 6);
    cargarAnimacion(caminataIzquierda, ":/sprites/nivel2/dexter/caminata/caminata_izquierda", 6);
    cargarAnimacion(caminataDerecha, ":/sprites/nivel2/dexter/caminata/caminata_derecha", 6);

    cargarAnimacion(reposoArriba, ":/sprites/nivel2/dexter/reposo/reposo_arriba", 6);
    cargarAnimacion(reposoAbajo, ":/sprites/nivel2/dexter/reposo/reposo_abajo", 6);
    cargarAnimacion(reposoIzquierda, ":/sprites/nivel2/dexter/reposo/reposo_izquierda", 6);
    cargarAnimacion(reposoDerecha, ":/sprites/nivel2/dexter/reposo/reposo_derecha", 6);


    cargarAnimacion(disparoArriba, ":/sprites/nivel2/dexter/disparo/disparo_arriba", 6);
    cargarAnimacion(disparoAbajo, ":/sprites/nivel2/dexter/disparo/disparo_abajo", 6);
    cargarAnimacion(disparoIzquierda, ":/sprites/nivel2/dexter/disparo/disparo_izquierda", 6);
    cargarAnimacion(disparoDerecha, ":/sprites/nivel2/dexter/disparo/disparo_derecha", 6);


    cargarAnimacion(empujadoArriba, ":/sprites/nivel2/dexter/empujado/empujado_arriba", 6);
    cargarAnimacion(empujadoAbajo, ":/sprites/nivel2/dexter/empujado/empujado_abajo", 6);
    cargarAnimacion(empujadoIzquierda, ":/sprites/nivel2/dexter/empujado/empujado_izquierda", 6);
    cargarAnimacion(empujadoDerecha, ":/sprites/nivel2/dexter/empujado/empujado_derecha", 6);

    cargarAnimacion(muerteArriba, ":/sprites/nivel2/dexter/muerte/muerte_arriba", 6);
    cargarAnimacion(muerteAbajo, ":/sprites/nivel2/dexter/muerte/muerte_abajo", 6);
    cargarAnimacion(muerteIzquierda, ":/sprites/nivel2/dexter/muerte/muerte_izquierda", 6);
    cargarAnimacion(muerteDerecha, ":/sprites/nivel2/dexter/muerte/muerte_derecha", 6);
}

void VistaNivel2::cargarSpritesBomba()
{
    cargarAnimacion(spritesMecha, ":/sprites/nivel2/bomba/mecha/mecha", 6);

    cargarAnimacion(fuegoCentro, ":/sprites/nivel2/bomba/explosion_centro/centro", 5);
    cargarAnimacion(fuegoHorizontal, ":/sprites/nivel2/bomba/explosion_horizontal/horizontal", 5);
    cargarAnimacion(fuegoVertical, ":/sprites/nivel2/bomba/explosion_vertical/vertical", 5);
    cargarAnimacion(puntaArriba, ":/sprites/nivel2/bomba/explosion_punta_arriba/punta_arriba", 5);
    cargarAnimacion(puntaAbajo, ":/sprites/nivel2/bomba/explosion_punta_abajo/punta_abajo", 5);
    cargarAnimacion(puntaIzquierda, ":/sprites/nivel2/bomba/explosion_punta_izquierda/punta_izquierda", 5);
    cargarAnimacion(puntaDerecha, ":/sprites/nivel2/bomba/explosion_punta_derecha/punta_derecha", 5);

    // La semilla del mono reutiliza la del nivel 1
    spriteSemilla = QPixmap(":/sprites/objetos/semilla/semilla_00.png");
    if (spriteSemilla.isNull())
    {
        throw std::runtime_error("No se pudo cargar la semilla del nivel 1");
    }
}

void VistaNivel2::cargarSpritesMapa()
{
    cargarAnimacion(spritesPiso, ":/sprites/nivel2/mapa/piso/piso", 3);
    cargarAnimacion(spritesParedFija, ":/sprites/nivel2/mapa/pared_fija/pared_fija", 1);
    cargarAnimacion(spritesParedRompible, ":/sprites/nivel2/mapa/pared_rompible/pared_rompible", 1);
    cargarAnimacion(spritesRompiendose, ":/sprites/nivel2/mapa/rompiendose/rompiendose", 5);
    cargarAnimacion(spritesPuertaCerrada, ":/sprites/nivel2/mapa/puerta/puerta_cerrada", 1);
    cargarAnimacion(spritesPuertaAbierta, ":/sprites/nivel2/mapa/puerta/puerta_abierta", 1);
}

void VistaNivel2::cargarSpritesArmadillo()
{
    QString ruta = ":/sprites/nivel2/armadillo/";
    QString direcciones[4] = {"abajo", "arriba", "izquierda", "derecha"};

    for (int d = 0; d < 4; d++)
    {
        cargarAnimacion(armadilloCaminata[d], ruta + "caminata/caminata_" + direcciones[d], 6);
        cargarAnimacion(armadilloEnrollandose[d], ruta + "enrollandose/enrollandose_" + direcciones[d], 4);
        cargarAnimacion(armadilloRodando[d], ruta + "rodando/rodando_" + direcciones[d], 4);
    }

    cargarAnimacion(armadilloGirando, ruta + "girando/girando", 4);
    cargarAnimacion(armadilloChoque, ruta + "choque/choque", 3);
    cargarAnimacion(armadilloAturdido, ruta + "aturdido/aturdido", 4);
    cargarAnimacion(armadilloMuerte, ruta + "muerte/muerte", 5);
}

// Crea una animacion donde murio cada enemigo y la va avanzando
void VistaNivel2::actualizarMuertesGraficas()
{
    // Muertes nuevas que nos aviso el nivel
    for (int i = 0; i < nivel.getCantidadMuertes(); i++)
    {
        QGraphicsPixmapItem *figura = escena->addPixmap(QPixmap());
        figura->setZValue(9);
        figura->setPos(MARGEN_X + nivel.getMuerteX(i) - 40, MARGEN_Y + nivel.getMuerteY(i) - 40);

        figurasMuertes.push_back(figura);
        tiposMuertes.push_back(nivel.getMuerteTipo(i));
        cuadrosMuertes.push_back(25);   // 5 fotogramas x 5 cuadros

        // Sonido segun el enemigo que murio
        if (nivel.getMuerteTipo(i) == Nivel2::MUERTE_NIEBLA)
        {
            sonidoMuerteNiebla->play();
        }
        else if (nivel.getMuerteTipo(i) == Nivel2::MUERTE_MONO)
        {
            sonidoMuerteMono->play();
        }
    }
    nivel.limpiarMuertes();

    int i = 0;
    while (i < (int)figurasMuertes.size())
    {
        // Cuando termina la animacion, la borramos
        if (cuadrosMuertes[i] <= 0)
        {
            delete figurasMuertes[i];
            figurasMuertes.erase(figurasMuertes.begin() + i);
            tiposMuertes.erase(tiposMuertes.begin() + i);
            cuadrosMuertes.erase(cuadrosMuertes.begin() + i);
            continue;
        }

        int fotograma = (25 - cuadrosMuertes[i]) / 5;

        // Cada enemigo tiene su propia animacion de muerte
        if (spritesCargados && tiposMuertes[i] == Nivel2::MUERTE_ARMADILLO)
        {
            figurasMuertes[i]->setPixmap(armadilloMuerte[fotograma]);
        }
        else if (spritesCargados && tiposMuertes[i] == Nivel2::MUERTE_NIEBLA)
        {
            figurasMuertes[i]->setPixmap(nieblaMuerte[fotograma]);
            figurasMuertes[i]->setOpacity(0.85);
        }

        else if (spritesCargados && tiposMuertes[i] == Nivel2::MUERTE_MONO)
        {
            figurasMuertes[i]->setPixmap(monoMuerte[fotograma]);

            // El mono se dibuja a la mitad: solo la primera vez ajustamos
            // la escala y corremos la figura para que quede centrada
            if (figurasMuertes[i]->scale() == 1.0)
            {
                figurasMuertes[i]->setTransformationMode(Qt::SmoothTransformation);
                figurasMuertes[i]->setScale(0.5);
                figurasMuertes[i]->moveBy(20, 20);
            }
        }

        cuadrosMuertes[i]--;
        i++;
    }
}

void VistaNivel2::cargarSpritesNiebla()
{
    QString ruta = ":/sprites/nivel2/niebla/";
    QString direcciones[4] = {"abajo", "arriba", "izquierda", "derecha"};

    for (int d = 0; d < 4; d++)
    {
        cargarAnimacion(nieblaFlotando[d], ruta + "flotando/flotando_" + direcciones[d], 6);
    }

    cargarAnimacion(nieblaMuerte, ruta + "muerte/muerte", 5);
}

void VistaNivel2::cargarSpritesMono()
{
    QString ruta = ":/sprites/nivel2/mono/";
    QString direcciones[4] = {"abajo", "arriba", "izquierda", "derecha"};

    for (int d = 0; d < 4; d++)
    {
        cargarAnimacion(monoCaminata[d], ruta + "caminata/caminata_" + direcciones[d], 6);
        cargarAnimacion(monoLanzando[d], ruta + "lanzando/lanzando_" + direcciones[d], 4);
    }

    cargarAnimacion(monoMuerte, ruta + "muerte/muerte", 5);
}

void VistaNivel2::cargarSpritesPoderes()
{
    QString ruta = ":/sprites/nivel2/poderes/";
    QString direcciones[4] = {"abajo", "arriba", "izquierda", "derecha"};

    cargarAnimacion(spritesSuero, ruta + "suero/suero", 4);
    cargarAnimacion(spritesPistola, ruta + "pistola/pistola", 4);

    for (int d = 0; d < 4; d++)
    {
        cargarAnimacion(spritesProyectil[d], ruta + "proyectil/proyectil_" + direcciones[d], 4);
    }
}

//------------------------------------------------ Sonido ---------------------------------//

QSoundEffect *VistaNivel2::cargarEfecto(const QString &ruta, float volumen)
{
    QSoundEffect *efecto = new QSoundEffect(this);
    efecto->setSource(QUrl(ruta));
    efecto->setVolume(volumen);
    efecto->setLoopCount(1);   // suena una sola vez
    return efecto;
}

void VistaNivel2::actualizarSonidos()
{
    if (nivel.huboExplosion())
    {
        sonidoExplosion->play();
    }

    if (nivel.huboDano())
    {
        sonidoDano->play();
    }

    if (nivel.huboBeneficio())
    {
        sonidoBeneficio->play();
    }

    // Alerta: suena cuando un armadillo se enrolla y se calla cuando
    // termina la embestida (para que no siga sonando en el choque)
    bool hayAlerta = false;
    bool sigueAtacando = false;
    const std::vector<Armadillo*> &armadillos = nivel.getArmadillos();
    for (int i = 0; i < (int)armadillos.size(); i++)
    {
        if (armadillos[i]->estaPreparando())
        {
            hayAlerta = true;
        }
        if (armadillos[i]->estaPreparando() || armadillos[i]->estaEmbistiendo())
        {
            sigueAtacando = true;
        }
    }

    if (hayAlerta && !habiaAlerta)
    {
        sonidoAlerta->play();
    }
    if (!sigueAtacando)
    {
        sonidoAlerta->stop();
    }
    habiaAlerta = hayAlerta;

    // Puerta: suena una sola vez cuando pasa de cerrada a abierta
    bool puertaAbierta = nivel.getMapa().estaPuertaAbierta();
    if (puertaAbierta && !puertaEstabaAbierta)
    {
        sonidoPuerta->play();
    }
    puertaEstabaAbierta = puertaAbierta;
}