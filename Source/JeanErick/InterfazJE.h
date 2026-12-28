// Menus del juego: principal (al arrancar), pausa (Esc, P o Start), opciones guardadas y volver a empezar.
// Solo actua en los mapas donde hay un jugador con kit (UKitFilo); en las plantillas de Epic no hace nada.
// Las pantallas estan en MenuJuego y el HUD en HudFilo.
//   -SinMenu           entra directo a jugar (las pruebas automaticas tambien lo saltan)
//   -PruebaInterfaz    recorre todas las pantallas, deja capturas en Saved/Vistas/interfaz_* y cierra
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TensionJE.h"
#include "InterfazJE.generated.h"

class ACameraActor;
class AEnemigoJE;
class APlayerController;
class SMenuJuego;
class SWidget;
class UKitFilo;

/** Opciones del jugador. Se guardan en GameUserSettings.ini, seccion [JeanErick.Opciones]. */
struct JEANERICK_API FOpcionesJE
{
	float Volumen = 1.f;
	float Musica = 1.f;
	float Efectos = 1.f;
	float Interfaz = 1.f;
	float Ambiente = 1.f;

	float Sensibilidad = 1.f;
	bool bInvertirY = false;
	float CampoVision = 95.f;
	/** 0 = sin sacudida de camara, 1 = la normal. */
	float Sacudida = 1.f;
	/** 0 = mando quieto, 1 = vibración completa. */
	float Vibracion = 1.f;
	bool MostrarDano = true;
	bool bSangre = true;
	int32 PerfilLuz = 1;
	bool bPasos = true;
	bool bIngles = false;
	/** Tamaño de toda la interfaz: 1, 1.15 o 1.3. */
	float TamanoTexto = 1.f;
	/** La ultima elegida al empezar a jugar (DificultadJE). */
	int32 Dificultad = 1;

	static FOpcionesJE& Get();
	void Guardar() const;
};

/** Cierre de una etapa: cuota fallida o Veta-9 terminada. */
struct FCierreJE
{
	FString Titulo, Detalle, Boton;
	TArray<TPair<FString, FString>> Filas;
	bool bFallo = false;
};

UCLASS()
class JEANERICK_API UInterfazJE : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual TStatId GetStatId() const override;

	/** Hay un menu abierto en el mundo de este objeto (para esconder el HUD). */
	static bool HayMenu(const UObject* Contexto);

	// Lo que hacen los botones. Se ejecuta en el siguiente cuadro, no dentro del evento del boton.
	void PedirJugar();
	void PedirPausa();
	void PedirReanudar();
	void PedirReiniciar();
	void PedirMenuPrincipal();
	void PedirSalir();
	/** Detiene el juego y muestra el resumen de cierre. */
	void PedirCierre(FCierreJE Datos);
	const FCierreJE& Cierre() const { return DatosCierre; }

	/** Pone las opciones en el juego (volumen, campo de vision, sacudida). */
	void AplicarOpciones();
	void Sonar(const TCHAR* Nombre) const;

	#if JE_PANEL_PRUEBAS
	// Panel de pruebas (F7): queda a la vista mientras se juega. F7 alterna entre jugar y ajustar con el raton.
	void AbrirLab();
	void CerrarLab();
	void CursorLab(bool Si);
	void CongelarLab();
	void PedirLab();
	void PedirCerrarLab();
	/** Cierra el panel y abre el modo creativo (CreativoJE). */
	void PedirCreativo();
	bool LabConCursor() const { return bLabCursor; }
	bool VerPercepcion=false;
	FName EnemigoLab=TEXT("Acechador");
	TMap<FString,bool> GruposLab;
	enum class EPrueba { Herir, Curar, Recargar, Pacifico, Marcar, Volver, Inicio, FPS };
	void Probar(EPrueba Accion);
	enum class ELab { Campo, Equipo, Reliquias, Llaves, Atributos, Fauna, Viaje, Monitor };
	bool TelemetriaLab=false, ColisionLab=false;
	float VelOriginalLab=0.f, TiempoOriginalLab=0.f;
	int32 ZonaDespegue=INDEX_NONE;
	FTransform DespegueLab=FTransform::Identity;
	void FinVueloLab();
	void TickLab();
	void HerramientaLab(ELab Tipo,int32 Id);
	int32 PaginaLab=int32(ELab::Fauna);
	float ValorLab(ELab Pag,int32 Id,bool Original=false) const;
	static void AjustarBaseLab(class UKitFilo* K,TMap<int32,float>& Bases,int32 Id,float Valor);
	static void FaunaLab(UWorld* Mundo,ACharacter* C,APlayerController* PC,int32 Id,int32 Nivel,TArray<TWeakObjectPtr<AEnemigoJE>>& Lista,FString& Mensaje);
	void AjustarLab(ELab Pag,int32 Id,float Valor);
	void ProbarCatalogo(ELab Tipo,int32 Id,class UDatosObjetoJE* Objeto=nullptr);
	TMap<int32,float> BasesPrueba;
	TArray<TWeakObjectPtr<AEnemigoJE>> FaunaPrueba;
	int32 NivelPrueba=1;
	FText Diagnostico() const;
	FString ResultadoPrueba;
	TOptional<FTransform> MarcaPrueba;
	FRotator VistaPrueba = FRotator::ZeroRotator;
	int32 ZonaPrueba = INDEX_NONE;
#endif
	UKitFilo* Kit() const { return KitActual.Get(); }
	APlayerController* Jugador() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type Tipo) const override;

private:
	void AlEncontrarKit();
	void AbrirMenu(bool bPrincipal);
	void CerrarMenu();
	void Recargar(bool bConMenu);
	void MoverCamaraMenu(float Dt);
	void PrepararPrueba();

	TWeakObjectPtr<UKitFilo> KitActual;
	void ActualizarMusica(float Dt);
	FTensionJE Tension;
	float AirePuesto=1;
	TWeakObjectPtr<class UAudioComponent> MusicaActiva;
	FName Tema, Entorno;
	TWeakObjectPtr<class UAudioComponent> AireActivo;
	double FinFrase=0, ProximaFrase=0;
	float EsperaMusica=0, ColaCombate=0;
	TSharedPtr<SMenuJuego> Menu;
	TSharedPtr<SWidget> MenuEnPantalla;
	TSharedPtr<SMenuJuego> PanelLab;
	TSharedPtr<SWidget> PanelLabEnPantalla;
	bool bLabCursor = false;
	TFunction<void()> Pendiente;
	FCierreJE DatosCierre;
	UPROPERTY()
	TObjectPtr<ACameraActor> Camara;
	FTransform VistaMenu;
	bool bPrincipal = false;
	float RelojMenu = 0.f;
	/** Pausa breve tras cerrar, para que la misma tecla no lo vuelva a abrir. */
	float EsperaTecla = 0.f;

	struct FPasoPrueba
	{
		float Cuando = 0.f;
		TFunction<void()> Que;
	};
	TArray<FPasoPrueba> Pasos;
	float RelojPrueba = 0.f;
	TWeakObjectPtr<AEnemigoJE> MonstruoDePrueba;
};
