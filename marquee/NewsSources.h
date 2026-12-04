#pragma once
// Newspapers for the news settings page, grouped by country, with their RSS feeds.
// One record per line: "country|id|flags|Name|feed URL".
//   country: code of the group (I18n.h C_xx text); "int" = international
//   flags:   's' = the feed is sorted newest first (reading stops after the N newest);
//            '-' = not sorted (read up to the byte limit and keep the newest)
// Kept in flash and read while the page is sent, so the list needs no RAM.
// Every feed was checked from the clock itself: some sites refuse it (El País Uruguay, The
// Washington Post) or are too slow for it (20minutos, The Guardian, El País España) and are left out.
#include <Arduino.h>

// One newspaper of NEWS_SOURCES, as read by nextNewsSource() (web.ino).
struct NewsSource {
  char country[4];
  char id[24];
  char flags[4];
  char name[32];
  char url[128];
};

#define DEFAULT_NEWS_SOURCE "ar-infobae"

static const char NEWS_SOURCES[] PROGMEM =
  "ar|ar-clarin|s|Clarín|https://www.clarin.com/rss/lo-ultimo/\n"
  "ar|ar-infobae|s|Infobae|https://www.infobae.com/arc/outboundfeeds/rss/\n"
  "ar|ar-lanacion|s|La Nación|https://www.lanacion.com.ar/arc/outboundfeeds/rss/?outputType=xml\n"
  "ar|ar-perfil|s|Perfil|https://www.perfil.com/feed\n"
  "ar|ar-ambito|-|Ámbito|https://www.ambito.com/rss/pages/home.xml\n"
  "ar|ar-tn|-|TN|https://tn.com.ar/arc/outboundfeeds/rss/?outputType=xml\n"
  "ar|ar-pagina12|-|Página 12|https://www.pagina12.com.ar/arc/outboundfeeds/rss/portada/?outputType=xml\n"
  "uy|uy-elobservador|-|El Observador|https://www.elobservador.com.uy/rss/pages/home.xml\n"
  "uy|uy-ladiaria|s|la diaria|https://ladiaria.com.uy/feeds/articulos/\n"
  "uy|uy-montevideo|s|Montevideo Portal|https://www.montevideo.com.uy/anxml.aspx?59\n"
  "uy|uy-subrayado|-|Subrayado|https://www.subrayado.com.uy/rss/pages/home.xml\n"
  "uy|uy-telemundo|s|Telemundo|https://www.teledoce.com/feed/\n"
  "cl|cl-latercera|-|La Tercera|https://www.latercera.com/arc/outboundfeeds/rss/?outputType=xml\n"
  "cl|cl-cooperativa|-|Cooperativa|https://www.cooperativa.cl/noticias/site/tax/port/all/rss_3___1.xml\n"
  "mx|mx-eluniversal|-|El Universal|https://www.eluniversal.com.mx/arc/outboundfeeds/rss/?outputType=xml\n"
  "mx|mx-elfinanciero|s|El Financiero|https://www.elfinanciero.com.mx/arc/outboundfeeds/rss/?outputType=xml\n"
  "co|co-eltiempo|s|El Tiempo|https://www.eltiempo.com/rss/colombia.xml\n"
  "co|co-semana|s|Semana|https://www.semana.com/arc/outboundfeeds/rss/?outputType=xml\n"
  "es|es-elmundo|-|El Mundo|https://e00-elmundo.uecdn.es/elmundo/rss/portada.xml\n"
  "es|es-abc|s|ABC|https://www.abc.es/rss/2.0/portada/\n"
  "es|es-lavanguardia|-|La Vanguardia|https://www.lavanguardia.com/rss/home.xml\n"
  "us|us-nyt|-|The New York Times|https://rss.nytimes.com/services/xml/rss/nyt/HomePage.xml\n"
  "us|us-fox|s|Fox News|https://moxie.foxnews.com/google-publisher/latest.xml\n"
  "us|us-npr|s|NPR|https://feeds.npr.org/1001/rss.xml\n"
  "gb|gb-bbc|-|BBC News|https://feeds.bbci.co.uk/news/rss.xml\n"
  "gb|gb-sky|-|Sky News|https://feeds.skynews.com/feeds/rss/home.xml\n"
  "int|int-bbcmundo|-|BBC Mundo|https://feeds.bbci.co.uk/mundo/rss.xml\n"
  "int|int-dw|s|DW Español|https://rss.dw.com/rdf/rss-sp-all\n"
  "int|int-france24|s|France 24|https://www.france24.com/es/rss\n";

// Ids used by the old NewsAPI version (conf.txt "newsSource=") -> ids of this list.
static const char NEWS_SOURCE_RENAMES[] PROGMEM =
  "la-nacion|ar-lanacion\n"
  "infobae|ar-infobae\n"
  "clarin|ar-clarin\n"
  "bbc-news|gb-bbc\n"
  "bbc-mundo|int-bbcmundo\n"
  "el-mundo|es-elmundo\n"
  "the-washington-post|us-washpost\n"
  "fox-news|us-fox\n"
  "the-new-york-times|us-nyt\n";
