// JediOtto - lettura delle ROM d'onda originali del JD-800, solo per uso personale.
// Le ROM NON sono nel progetto: si mettono nella cartella Documenti/MBStudio91/JediOtto/ROM.
// Formato reimplementato da zero: indirizzi e dati sbrogliati, tabelle di onde e campioni, delta a 8 bit con scorrimento.
#pragma once
#include <string>
#include <vector>
#include "Waves.h"

namespace jediotto
{
// cartella predefinita delle ROM (Documenti/MBStudio91/JediOtto/ROM)
std::string defaultRomFolder();
// carica le 3 ROM se presenti; aggiunge le 108 onde in ordine ufficiale. Restituisce un messaggio per il display.
std::string loadJdRoms (const std::string& folder, std::vector<Wave>& out);
}
