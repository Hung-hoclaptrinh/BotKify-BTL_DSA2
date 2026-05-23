#include "Playlist.h"
Song::Song(int id,
           string title,
           string artist,
           string album,
           int duration,
           int score,
           string url)
    : id(id),
      title(title),
      artist(artist),
      album(album),
      duration(duration),
      score(score),
      url(url),
      play_count(0)
{
}

std::string Song::toString() const {
    std::ostringstream oss;
    oss << "Song[id=" << id 
        << ", title=\"" << title << "\""
        << ", artist=\"" << artist << "\""
        << ", album=\"" << album << "\""
        << ", duration=" << duration
        << ", score=" << score
        << ", url=\"" << url << "\""
        << ", play_count=" << play_count
        << "]";
    return oss.str();
}

// TODO: Student can implement additional methods for Song here

// =======================
// Playlist implementation
// =======================

Playlist::Playlist(string name)
    : name(name),
      size(0),
      currentIndex(-1)
#ifdef USE_THREADED_AVL
    , currentIt(songs.endIt()),
      hasCurrent(false)
#endif
{
}

SongKey Playlist::makeKey(Song* s) const {
    string str = s->toString();
    int idPos = str.find("id=") + 3;
    int idEnd = str.find(",", idPos);
    int id = stoi(str.substr(idPos, idEnd - idPos));

    int titlePos = str.find("title=\"") + 7;
    int titleEnd = str.find("\", artist=");
    string title = str.substr(titlePos, titleEnd - titlePos);

    return SongKey(title, id);
}

void Playlist::resetPlayback() {
    currentIndex = -1;
#ifdef USE_THREADED_AVL
    hasCurrent = false;
    currentIt = songs.endIt();
#endif
}

int Playlist::getSize() const {
    return size;
}

bool Playlist::empty() const {
    return size == 0;
}

void Playlist::clear() {
#ifdef USE_THREADED_AVL
    for (auto it = songs.beginIt(); !it.isNull(); ++it) {
        if (it.value()) delete it.value();
    }
#else
    auto keys = songs.ascendingList();
    for (const auto& key : keys) {
        Song** sPtr = songs.find(key);
        if (sPtr && *sPtr) {
            delete *sPtr;
        }
    }
#endif
    songs.clear();
    size = 0;
    resetPlayback();
}

void Playlist::addSong(Song* s) {
    SongKey key = makeKey(s);
    
#ifndef USE_THREADED_AVL
    SongKey currentPlayingKey;
    if (currentIndex != -1) {
        auto keys = songs.ascendingList();
        auto it = keys.begin();
        std::advance(it, currentIndex);
        currentPlayingKey = *it;
    }
#endif

    if (songs.insert(key, s)) {
        size++;

#ifdef USE_THREADED_AVL
        if (hasCurrent) {
            if (key < currentIt.key()) currentIndex++;
        }
#else
        if (currentIndex != -1) {
            if (key < currentPlayingKey) currentIndex++;
        }
#endif
    }
}

void Playlist::removeSong(int index) {
    if (index < 0 || index >= size) return;
    SongKey key;
    Song* s = nullptr;
#ifdef USE_THREADED_AVL
    auto it = songs.beginIt();
    for (int i = 0; i < index && !it.isNull(); ++i) ++it;
    key = it.key();
    s = it.value();
#else
    auto keys = songs.ascendingList();
    auto listIt = keys.begin();
    std::advance(listIt, index);
    key = *listIt;
    
    Song** sPtr = songs.find(key);
    s = sPtr ? *sPtr : nullptr;
#endif
    
    bool isCurrentSong = false;
#ifdef USE_THREADED_AVL
    SongKey playingKey;
    if (hasCurrent) {
        playingKey = currentIt.key();
        if (playingKey == key) isCurrentSong = true;
    }
#else
    if (currentIndex == index) isCurrentSong = true;
#endif
    
    songs.erase(key);
    size--;
    if (s) delete s;
    
    if (isCurrentSong) {
        if (size == 0) {
            resetPlayback();
        } else {
            if (currentIndex >= size) currentIndex = 0;
#ifdef USE_THREADED_AVL
            currentIt = songs.beginIt();
            for (int i = 0; i < currentIndex && !currentIt.isNull(); ++i) ++currentIt;
            hasCurrent = !currentIt.isNull();
#endif
        }
    } else {
        if (index < currentIndex) {
            currentIndex--;
        }
#ifdef USE_THREADED_AVL
        if (hasCurrent) {
            currentIt = songs.findIt(playingKey);
        }
#endif
    }
}

Song* Playlist::getSong(int index) const {
    if (index < 0 || index >= size) return nullptr;
#ifdef USE_THREADED_AVL
    Playlist* nonConstThis = const_cast<Playlist*>(this);
    auto it = nonConstThis->songs.beginIt();
    for (int i = 0; i < index && !it.isNull(); ++i) ++it;
    return it.isNull() ? nullptr : it.value();
#else
    auto keys = songs.ascendingList();
    auto it = keys.begin();
    std::advance(it, index);
    Playlist* nonConstThis = const_cast<Playlist*>(this);
    Song** sPtr = nonConstThis->songs.find(*it);
    return sPtr ? *sPtr : nullptr;
#endif
}

Song* Playlist::playNext() {
    if (size == 0) return nullptr;
#ifdef USE_THREADED_AVL
    if (!hasCurrent) {
        currentIt = songs.beginIt();
        hasCurrent = true;
        currentIndex = 0;
    } else {
        ++currentIt;
        if (currentIt.isNull()) {
            currentIt = songs.beginIt();
            currentIndex = 0;
        } else {
            currentIndex++;
        }
    }
    return currentIt.isNull() ? nullptr : currentIt.value();
#else
    if (currentIndex == -1) {
        currentIndex = 0;
    } else {
        if (currentIndex >= size - 1) {
            currentIndex = 0;
        } else {
            currentIndex++;
        }
    }
    return getSong(currentIndex);
#endif
}

Song* Playlist::playPrevious() {
    if (size == 0) return nullptr;
#ifdef USE_THREADED_AVL
    if (!hasCurrent) {
        currentIt = songs.rbeginIt();
        hasCurrent = true;
        currentIndex = size - 1;
    } else {
        if (currentIndex <= 0) {
            currentIt = songs.rbeginIt();
            currentIndex = size - 1;
        } else {
            --currentIt;
            currentIndex--;
        }
    }
    return currentIt.isNull() ? nullptr : currentIt.value();
#else
    if (currentIndex == -1) {
        currentIndex = size - 1;
    } else {
        if (currentIndex <= 0) {
            currentIndex = size - 1;
        } else {
            currentIndex--;
        }
    }
    return getSong(currentIndex);
#endif
}

// =======================
// Score-related
// =======================

int Playlist::getTotalScore() {
    int total = 0;
#ifdef USE_THREADED_AVL
    Playlist* nonConstThis = const_cast<Playlist*>(this);
    for (auto it = nonConstThis->songs.beginIt(); !it.isNull(); ++it) {
        total += it.value()->getScore();
    }
#else
    auto keys = songs.ascendingList();
    for (const auto& key : keys) {
        Song** sPtr = songs.find(key);
        if (sPtr && *sPtr) {
            total += (*sPtr)->getScore();
        }
    }
#endif
    return total;
}

bool Playlist::compareTo(const Playlist& p, int numSong) {
    int score1 = 0;
    int score2 = 0;
    
#ifdef USE_THREADED_AVL
    Playlist* nonConstThis = const_cast<Playlist*>(this);
    auto it1 = nonConstThis->songs.beginIt();
    int c1 = 0;
    while (!it1.isNull() && c1 < numSong) {
        score1 += it1.value()->getScore();
        ++it1;
        ++c1;
    }

    Playlist* nonConstP = const_cast<Playlist*>(&p);
    auto it2 = nonConstP->songs.beginIt();
    int c2 = 0;
    while (!it2.isNull() && c2 < numSong) {
        score2 += it2.value()->getScore();
        ++it2;
        ++c2;
    }
#else
    auto keys1 = songs.ascendingList();
    auto it1 = keys1.begin();
    int c1 = 0;
    Playlist* nonConstThis = const_cast<Playlist*>(this);
    while (it1 != keys1.end() && c1 < numSong) {
        Song** sPtr = nonConstThis->songs.find(*it1);
        if (sPtr && *sPtr) score1 += (*sPtr)->getScore();
        ++it1;
        ++c1;
    }

    auto keys2 = p.songs.ascendingList();
    auto it2 = keys2.begin();
    int c2 = 0;
    Playlist* nonConstP = const_cast<Playlist*>(&p);
    while (it2 != keys2.end() && c2 < numSong) {
        Song** sPtr = nonConstP->songs.find(*it2);
        if (sPtr && *sPtr) score2 += (*sPtr)->getScore();
        ++it2;
        ++c2;
    }
#endif

    return score1 >= score2;
}

// =======================
// Advanced playing modes
// =======================

void Playlist::playRandom(int index) {
    if (index < 0 || index >= size) return;
    currentIndex = index;
#ifdef USE_THREADED_AVL
    currentIt = songs.beginIt();
    for (int i = 0; i < index && !currentIt.isNull(); ++i) ++currentIt;
    hasCurrent = !currentIt.isNull();
#endif
}

int Playlist::playApproximate(int step) {
    if (size == 0) return -1;
#ifdef USE_THREADED_AVL
    int startIdx = hasCurrent ? currentIndex : 0;
    int newIdx = startIdx + step;
    // Wrap-around using modulo
    newIdx = newIdx % size;
    if (newIdx < 0) newIdx += size;

    if (!hasCurrent) {
        hasCurrent = true;
        currentIt = songs.beginIt();
        currentIndex = 0;
    }

    if (newIdx > currentIndex) {
        while (currentIndex < newIdx && !currentIt.isNull()) {
            ++currentIt;
            currentIndex++;
        }
    } else if (newIdx < currentIndex) {
        while (currentIndex > newIdx && !currentIt.isNull()) {
            --currentIt;
            currentIndex--;
        }
    }
    return currentIndex;
#else
    int startIdx = (currentIndex == -1) ? 0 : currentIndex;
    int newIdx = startIdx + step;
    // Wrap-around using modulo
    newIdx = newIdx % size;
    if (newIdx < 0) newIdx += size;
    currentIndex = newIdx;
    return currentIndex;
#endif
}