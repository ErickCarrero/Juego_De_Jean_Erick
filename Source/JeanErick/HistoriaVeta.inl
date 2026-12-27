// El índice es también la versión de progreso guardada. No reordenar los hitos.
namespace HistoriaVeta
{
    struct FHito
    {
        FVector Pie;
        const TCHAR* Capitulo;
        const TCHAR* Pista;
        const TCHAR* Accion;
        const TCHAR* Mensaje;
        int32 Pago;
    };
    const FHito Ruta[]={
        {{-3550,325,0},TEXT("Señal perdida"),TEXT("Radio junto a la rampa"),TEXT("Reproducir cinta de Mara"),
            TEXT("Mara · ¿Me oyen? Cerré el pozo.\nDejé la otra cinta junto al ascensor."),0},
        {{5460,1680,0},TEXT("Señal perdida"),TEXT("Cinta · Ascensor, entrada"),TEXT("Escuchar al capataz"),
            TEXT("Sol · Los tres relés están muertos.\nBaja por el panel lateral del ascensor."),75},
        {{5590,1670,-4236.066},TEXT("Energía de emergencia"),TEXT("Generador · Galería I"),TEXT("Arrancar generador I"),
            TEXT("Relé I · Luz de emergencia activa.\nSe detectan vibraciones bajo el pozo."),0},
        {{5590,1670,-6087.605},TEXT("Energía de emergencia"),TEXT("Generador · Galería II"),TEXT("Arrancar generador II"),
            TEXT("Relé II · Registro térmico restaurado.\nHay cientos de focos de calor."),0},
        {{5590,1670,-7729.884},TEXT("Energía de emergencia"),TEXT("Generador · Galería III"),TEXT("Arrancar generador III"),
            TEXT("Relé III · Baliza de Mara localizada.\nActiva el taladro en Operaciones.\nTras el sondeo, salta por la abertura."),150},
        {{4170,210,-14900},TEXT("El último descenso"),TEXT("Caja negra · Entrada de la Sima"),TEXT("Descifrar la caja negra"),
            TEXT("Mara · La broca rompió el nido.\nLas crías subieron por los conductos.\nLa reina sigue aquí. Toma una muestra."),175},
        {{11100,340,-14900},TEXT("La reina de la Sima"),TEXT("Extrae ADN del nido"),TEXT("Extraer muestra N-9"),
            TEXT("Muestra N-9 archivada · Tejido de Nahra.\nLa señal de Mara llegó a Puerto Madera.\nVuelve en la nave para cerrar el caso."),300}
    };
    constexpr int32 Fin=UE_ARRAY_COUNT(Ruta);
}

void APlanetaMinas::FijarHistoria(int32 Paso)
{
    Historia=FMath::Clamp(Paso,0,HistoriaVeta::Fin);
    for(int32 I=0;I<BalizasHistoria.Num();++I)
        BalizasHistoria[I]->SetVisibility(I==Historia);
}

bool APlanetaMinas::HistoriaCompleta() const { return Historia>=HistoriaVeta::Fin; }

void APlanetaMinas::MontarHistoria()
{
    if(!BalizasHistoria.IsEmpty() || FParse::Param(FCommandLine::Get(),TEXT("RedVeta"))) return;
    auto* Cubo=MallaMinas(TEXT("Cube"));
    auto* Chasis=Lote(TEXT("EstacionesN9"),Cubo,FLinearColor(.04,.08,.14),0,.65,.45,false).M;
    auto* Cobre=Lote(TEXT("ConectoresN9"),Cubo,FLinearColor(.92,.29,.05),.1,.45,.35,false).M;
    for(int32 I=0;I<HistoriaVeta::Fin;++I)
    {
        const FVector P=HistoriaVeta::Ruta[I].Pie;
        const bool MotorLocal=I>=2 && I<=4;
        const float Ancho=MotorLocal?84:48;
        CajaMinas(Chasis,P+FVector(0,0,45),FVector(42,Ancho,90));
        for(int H:{9,86}) CajaMinas(Cobre,P+FVector(0,0,H),FVector(46,Ancho+4,8));
        if(MotorLocal) for(int H:{26,41,56,71})
            CajaMinas(Cobre,P+FVector(0,0,H),FVector(45,Ancho-16,4));
        auto* LuzHito=Lote(*FString::Printf(TEXT("BalizaN9_%d"),I),Cubo,FLinearColor(.01,.92,.82),3,0,.28,false).M;
        BalizasHistoria.Add(LuzHito);
        CajaMinas(LuzHito,P+FVector(0,0,93),FVector(34,Ancho-10,7));
        for(int S:{-1,1})
            CajaMinas(LuzHito,P+FVector(0,S*10,162),FVector(6,28,6),FRotator(0,0,-S*36));
        LuzHito->SetCastShadow(false);
    }
    FijarHistoria(Historia);
}

FString APlanetaMinas::DiarioHistoria(bool Terminal) const
{
    if(Historia>=HistoriaVeta::Fin) return IdiomaJE::Tr(TEXT("Archivo N-9 · Muestra de Nahra"));
    const auto& H=HistoriaVeta::Ruta[Historia];
    const bool EnSima=UGameplayStatics::GetPlayerPawn(this,0) &&
        GetActorTransform().InverseTransformPosition(UGameplayStatics::GetPlayerPawn(this,0)->GetActorLocation()).Z<CotaPaso;
    FString Pista=H.Pista;
    if(Historia>=5 && !EnSima)
        Pista=SegundosSondeo<0 ? TEXT("Taladro · Operaciones") :
            SegundosSondeo<62 ? TEXT("Espera el fin del sondeo") : TEXT("Salta al pozo abierto");
    else if(Historia==6 && !bNahraVencida) Pista=bPacifico ? TEXT("Activa combate con F6") : TEXT("Derrota a Nahra");
    const int32 FinEtapa=Historia<2?1:Historia<5?4:Historia;
    if(Terminal)
        return FString::Printf(TEXT("%s · %d cr\n%s\n%s"),*IdiomaJE::Tr(H.Capitulo),HistoriaVeta::Ruta[FinEtapa].Pago,
            *IdiomaJE::Tr(Historia==0?TEXT("Una minera pide auxilio por radio."):HistoriaVeta::Ruta[Historia-1].Mensaje),*IdiomaJE::Tr(Pista));
    return FString::Printf(TEXT("%s  %d/7\n%s"),*IdiomaJE::Tr(H.Capitulo),Historia,*IdiomaJE::Tr(Pista));
}

bool APlanetaMinas::UsarHistoria(APawn* P,bool Usar,FString& Ayuda,FString& Premio,int32& Saldo)
{
    if(!P || Historia>=BalizasHistoria.Num() || !HasAuthority()) return false;
    const auto& H=HistoriaVeta::Ruta[Historia];
    const FVector Pie=GetActorTransform().InverseTransformPosition(P->GetActorLocation())-FVector(0,0,P->GetSimpleCollisionHalfHeight());
    if(FVector::Dist(Pie,H.Pie)>205 || (Historia==6 && !bNahraVencida)) return false;
    Ayuda=FString(TEXT("[E] "))+IdiomaJE::Tr(H.Accion);
    if(Usar)
    {
        Premio=IdiomaJE::Tr(H.Mensaje);
        Saldo+=H.Pago;
        if(H.Pago) Premio+=JE_FORMATO("\nCapítulo completo · +%d cr","\nChapter complete · +%d cr",H.Pago);
        FijarHistoria(Historia+1);
        Ayuda.Reset();
    }
    return true;
}

void APlanetaMinas::ProbarHistoria(APawn* P)
{
    const int32 Antes=Historia;
    const FTransform Inicio=P->GetActorTransform();
    const bool Reina=bNahraVencida;
    bNahraVencida=false;
    FijarHistoria(0);
    FString A,B;
    int32 Saldo=0;
    bool Ok=true;
    for(int I=0;I<HistoriaVeta::Fin;++I)
    {
        const FVector Pie=HistoriaVeta::Ruta[I].Pie;
        FHitResult Hit;
        auto Mundo=[this,Pie](double Z){return GetActorTransform().TransformPosition(Pie+FVector(0,0,Z));};
        const bool Piso=GetWorld()->LineTraceSingleByChannel(Hit,Mundo(120),Mundo(-170),ECC_Visibility,FCollisionQueryParams(NAME_None,false,P));
        P->SetActorLocation(Mundo(P->GetSimpleCollisionHalfHeight()),false,nullptr,ETeleportType::TeleportPhysics);
        if(I==6)
        {
            Ok&=!UsarHistoria(P,true,A,B,Saldo);
            bNahraVencida=true;
        }
        Ok&=UsarHistoria(P,false,A,B,Saldo) && Historia==I;
        if(IdiomaJE::Ingles())
        {
            const auto& H=HistoriaVeta::Ruta[I];
            Ok&=IdiomaJE::Tr(H.Pista)!=H.Pista && A!=FString(TEXT("[E] "))+H.Accion;
            Ok&=DiarioHistoria(false).StartsWith(IdiomaJE::Tr(H.Capitulo)) && IdiomaJE::Tr(H.Capitulo)!=H.Capitulo;
        }
        Ok&=UsarHistoria(P,true,A,B,Saldo) && Historia==I+1;
        if(IdiomaJE::Ingles()) Ok&=!B.StartsWith(HistoriaVeta::Ruta[I].Mensaje);
        Ok&=!UsarHistoria(P,true,A,B,Saldo);
        UE_LOG(LogTemp,Display,TEXT("HISTORIA_QA paso=%d piso=%d altura=%.1f saldo=%d ok=%d"),Historia,Piso,Hit.ImpactPoint.Z-Mundo(0).Z,Saldo,Ok);
    }
    UE_LOG(LogTemp,Display,TEXT("HISTORIA_QA fin=%d %s"),Ok && Saldo==700,*DiarioHistoria(true));
    FijarHistoria(Antes);
    bNahraVencida=Reina;
    P->SetActorTransform(Inicio,false,nullptr,ETeleportType::TeleportPhysics);
}
