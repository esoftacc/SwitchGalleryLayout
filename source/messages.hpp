#pragma once

#include <array>
#include <switch.h>

struct Messages {
    const char* video;
    const char* tooLarge;
    const char* empty;
    const char* unreadable;
    const char* loading;
    const char* browse;
    const char* close;
    const char* hide;
    const char* counter;
};

inline const Messages& messagesFor(SetLanguage language) {
    constexpr Messages english{"Video playback is unavailable", "This photo is too large",
        "No captures in Album", "Unable to open this capture", "Loading…", "Browse", "Close", "Hide", "%d of %d"};
    constexpr Messages french{"La vidéo ne peut pas être lue", "Cette photo est trop grande",
        "Aucune capture dans l’album", "Impossible d’ouvrir cette capture", "Chargement…", "Parcourir", "Fermer", "Masquer", "%d sur %d"};
    constexpr Messages simplified{"无法播放此视频", "照片太大", "相册中没有截图或视频",
        "无法打开此项目", "正在加载…", "浏览", "关闭", "隐藏", "%d / %d"};
    constexpr Messages traditional{"無法播放此影片", "照片太大", "相簿中沒有截圖或影片",
        "無法開啟此項目", "載入中…", "瀏覽", "關閉", "隱藏", "%d / %d"};

    static constexpr auto translations = std::array{
        Messages{"動画は再生できません", "画像のサイズが大きすぎます",
            "アルバムに画像や動画がありません", "この項目を開けません", "読み込み中…", "切り替え", "閉じる", "非表示", "%d / %d"},
        english,
        french,
        Messages{"Das Video kann nicht abgespielt werden", "Dieses Foto ist zu groß",
            "Keine Aufnahmen im Album", "Diese Aufnahme lässt sich nicht öffnen", "Wird geladen…", "Blättern", "Schließen", "Ausblenden", "%d von %d"},
        Messages{"Impossibile riprodurre il video", "La foto è troppo grande",
            "Nessuna acquisizione nell’album", "Impossibile aprire questa acquisizione", "Caricamento…", "Sfoglia", "Chiudi", "Nascondi", "%d di %d"},
        Messages{"No se puede reproducir el vídeo", "La foto es demasiado grande",
            "No hay capturas en el álbum", "No se puede abrir esta captura", "Cargando…", "Explorar", "Cerrar", "Ocultar", "%d de %d"},
        simplified,
        Messages{"동영상을 재생할 수 없습니다", "사진 크기가 너무 큽니다",
            "앨범에 캡처가 없습니다", "이 캡처를 열 수 없습니다", "불러오는 중…", "둘러보기", "닫기", "숨기기", "%d / %d"},
        Messages{"Deze video kan niet worden afgespeeld", "Deze foto is te groot",
            "Geen opnamen in het album", "Deze opname kan niet worden geopend", "Laden…", "Bladeren", "Sluiten", "Verbergen", "%d van %d"},
        Messages{"Não é possível reproduzir o vídeo", "A fotografia é demasiado grande",
            "Não há capturas no álbum", "Não é possível abrir esta captura", "A carregar…", "Percorrer", "Fechar", "Ocultar", "%d de %d"},
        Messages{"Видео недоступно для просмотра", "Размер фото слишком большой",
            "В альбоме пока нет снимков или видео", "Не удалось открыть этот снимок", "Загрузка…", "Листать", "Закрыть", "Скрыть", "%d из %d"},
        traditional,
        english,
        french,
        Messages{"No se puede reproducir el video", "La foto es demasiado grande",
            "No hay capturas en el álbum", "No se puede abrir esta captura", "Cargando…", "Explorar", "Cerrar", "Ocultar", "%d de %d"},
        simplified,
        traditional,
        Messages{"Não é possível reproduzir o vídeo", "A foto é muito grande",
            "Não há capturas no álbum", "Não foi possível abrir esta captura", "Carregando…", "Navegar", "Fechar", "Ocultar", "%d de %d"}
    };
    static_assert(translations.size() == SetLanguage_Total);
    const auto index = static_cast<std::size_t>(language);
    return index < translations.size() ? translations[index] : translations[SetLanguage_ENUS];
}
