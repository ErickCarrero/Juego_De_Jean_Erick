#include "DatosJE.h"

FLinearColor UDatosObjetoJE::ColorDeRareza(ERarezaJE R)
{
	switch (R)
	{
	case ERarezaJE::Comun:      return FLinearColor(0.85f, 0.85f, 0.85f);
	case ERarezaJE::PocoComun:  return FLinearColor(0.35f, 0.85f, 0.35f);
	case ERarezaJE::Rara:       return FLinearColor(0.3f, 0.55f, 1.f);
	case ERarezaJE::Epica:      return FLinearColor(0.7f, 0.35f, 1.f);
	case ERarezaJE::Legendaria: return FLinearColor(1.f, 0.7f, 0.2f);
	case ERarezaJE::Biologica: return FLinearColor(1.f,.055f,.04f);
	default:                    return FLinearColor(1.f, 0.3f, 0.3f);
	}
}
