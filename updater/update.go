// Update.exe is independent of the client so it can replace a closed game.
package main

import (
	"archive/zip"
	"bytes"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"os"
	"path/filepath"
	"regexp"
	"sort"
	"strings"
	"time"
)

const repo = "ArticlessCZ-Coder/captain-claw-coop"
const assetName = "Captain-Claw-Coop-Windows.zip"
const maxBytes = 192 << 20 // Current builds are about 33 MiB.
const pending = ".claw-pending"
const backup = ".claw-backup"

// Compare date and serial as four fixed-width fields, including prereleases.
var tagPattern = regexp.MustCompile("^v[0-9]{4}\\.[0-9]{2}\\.[0-9]{2}\\.[0-9]{3}$")

type asset struct {
	ID           int64
	Name, Digest string
	Size         int64
}
type release struct {
	Tag    string `json:"tag_name"`
	Draft  bool
	Assets []asset
}

var client = &http.Client{Timeout: 4 * time.Minute, CheckRedirect: func(req *http.Request, via []*http.Request) error {
	host := req.URL.Hostname()
	if len(via) > 4 || req.URL.Scheme != "https" || (host != "api.github.com" && host != "github.com" && !strings.HasSuffix(host, ".githubusercontent.com")) {
		return errors.New("unexpected download destination")
	}
	return nil
}}

// Use the fixed repository API for both metadata and asset bytes.
func fetch(suffix, mime string, limit int64) ([]byte, error) {
	req, err := http.NewRequest("GET", "https://api.github.com/repos/"+repo+"/releases"+suffix, nil)
	if err != nil {
		return nil, err
	}
	req.Header.Set("Accept", mime)
	req.Header.Set("User-Agent", "Captain-Claw-Coop-Updater")
	res, err := client.Do(req)
	if err != nil {
		return nil, errors.New("Could not reach GitHub. Check your connection and retry.")
	}
	defer res.Body.Close()
	if res.StatusCode != 200 {
		return nil, fmt.Errorf("GitHub returned HTTP %d. Try again later.", res.StatusCode)
	}
	b, err := io.ReadAll(io.LimitReader(res.Body, limit+1))
	if err != nil || int64(len(b)) > limit {
		return nil, errors.New("Incomplete or oversized download.")
	}
	return b, nil
}

func latest(list []release) (string, asset) {
	var tag string
	var pick asset
	for _, r := range list {
		if r.Draft || !tagPattern.MatchString(r.Tag) || r.Tag <= tag {
			continue
		}
		for _, a := range r.Assets {
			if a.Name == assetName {
				tag, pick = r.Tag, a
				break
			}
		}
	}
	return tag, pick
}

// Only the game's shipped files are replaceable. User data is never extracted.
var shipped = strings.Fields("openclaw-coop.exe claw-link.exe claw-link-notices.txt online-service.txt ASSETS.ZIP MENU.xml clacon.ttf console02.tga MidiProc.exe SDL2.dll SDL2_gfx.dll SDL2_image.dll SDL2_mixer.dll SDL2_ttf.dll libfreetype-6.dll libpng16-16.dll libwap.dll zlib1.dll msvcp140.dll vcruntime140.dll LICENSE.txt ONLINE.md COOP.md UPDATES.md START-HERE.txt Source/source.zip Source/gfx/SDL2_gfxPrimitives.c Source/gfx/SDL2_rotozoom.c Source/gfx/SDL2_gfxPrimitives.h Source/gfx/SDL2_gfxPrimitives_font.h Source/gfx/SDL2_rotozoom.h version.txt")
var media = regexp.MustCompile("^(scarlet-frames/[0-9]{1,4}\\.png|(duo-voice|scarlet-voice)/[a-z0-9_-]{1,96}\\.wav)$")

func allowed(name string) bool {
	if !filepath.IsLocal(name) || strings.ContainsAny(name, "\\:") {
		return false
	}
	for _, n := range shipped {
		if n == name {
			return true
		}
	}
	return media.MatchString(name)
}

// Refuse any linked ancestor inside the game tree.
func checkParents(root, name string) error {
	for parent := filepath.Dir(name); parent != "."; parent = filepath.Dir(parent) {
		if _, err := exists(filepath.Join(root, parent), true); err != nil {
			return err
		}
	}
	return nil
}

// Stage and validate every managed file before touching the installation.
func extract(data []byte, tag, stage string) ([]string, error) {
	r, err := zip.NewReader(bytes.NewReader(data), int64(len(data)))
	if err != nil {
		return nil, err
	}
	if len(r.File) > 4096 {
		return nil, errors.New("Too many files in release.")
	}
	names := []string{}
	seen := map[string]bool{}
	remaining := int64(512 << 20)
	for _, f := range r.File {
		if !allowed(f.Name) {
			continue
		}
		if !f.Mode().IsRegular() || seen[f.Name] || f.UncompressedSize64 > uint64(remaining) {
			return nil, errors.New("Invalid release contents.")
		}
		seen[f.Name] = true
		to := filepath.Join(stage, f.Name)
		if err = os.MkdirAll(filepath.Dir(to), 0755); err != nil {
			return nil, err
		}
		in, err := f.Open()
		if err != nil {
			return nil, err
		}
		out, err := os.OpenFile(to, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0644)
		if err != nil {
			in.Close()
			return nil, err
		}
		n, e := io.Copy(out, io.LimitReader(in, remaining+1))
		err = errors.Join(e, in.Close(), out.Close())
		if err != nil {
			return nil, err
		}
		remaining -= n
		if n == 0 || remaining < 0 || uint64(n) != f.UncompressedSize64 {
			return nil, errors.New("Incomplete release.")
		}
		names = append(names, f.Name)
	}
	for _, n := range shipped {
		if !seen[n] {
			return nil, fmt.Errorf("Release missing %s", n)
		}
	}
	for i := 0; i < 102; i++ {
		if !seen[fmt.Sprintf("scarlet-frames/%d.png", i)] {
			return nil, errors.New("Missing Scarlet frames.")
		}
	}
	marker, err := os.ReadFile(filepath.Join(stage, "version.txt"))
	if err != nil || strings.TrimSpace(string(marker)) != tag {
		return nil, errors.New("Release version mismatch.")
	}
	sort.Strings(names)
	return names, nil
}

// Refuse links or non-regular destinations, including linked media folders.
func exists(path string, dir bool) (bool, error) {
	info, err := os.Lstat(path)
	if os.IsNotExist(err) {
		return false, nil
	}
	if err != nil {
		return false, err
	}
	if info.Mode()&os.ModeSymlink != 0 || info.IsDir() != dir || (!dir && !info.Mode().IsRegular()) {
		return false, fmt.Errorf("Unexpected file type: %s", path)
	}
	return true, nil
}

func move(from, to string) error {
	if err := os.MkdirAll(filepath.Dir(to), 0755); err != nil {
		return err
	}
	return os.Rename(from, to)
}

// Recover using only validated relative game paths. A moved old file is
// the receipt for each completed rename. Recovery can itself be retried.
type entry struct {
	Name string
	Old  bool
}

func recoverUpdate(root string) error {
	txn := filepath.Join(root, pending)
	ok, err := exists(txn, true)
	if err != nil || !ok {
		return err
	}
	raw, err := os.ReadFile(filepath.Join(txn, "journal.json"))
	if err != nil {
		return err
	}
	var plan []entry
	if err = json.Unmarshal(raw, &plan); err != nil {
		return err
	}
	for _, e := range plan {
		if !allowed(e.Name) {
			return errors.New("Invalid recovery journal.")
		}
		for _, base := range []string{root, filepath.Join(txn, "old"), filepath.Join(txn, "new")} {
			if _, err = exists(base, true); err != nil {
				return err
			}
			if err = checkParents(base, e.Name); err != nil {
				return err
			}
		}
		old := filepath.Join(txn, "old", e.Name)
		dest := filepath.Join(root, e.Name)
		staged := filepath.Join(txn, "new", e.Name)
		saved, err := exists(old, false)
		if err != nil {
			return err
		}
		if e.Old && !saved {
			continue
		}
		ready, err := exists(staged, false)
		if err != nil {
			return err
		}
		present, err := exists(dest, false)
		if err != nil {
			return err
		}
		if !ready && present {
			if err = move(dest, staged); err != nil {
				return err
			}
		}
		if saved {
			if err = move(old, dest); err != nil {
				return err
			}
		}
	}
	return os.RemoveAll(txn)
}

func install(root string, data []byte, tag string, rename func(string, string) error) error {
	tmp, err := os.MkdirTemp(root, ".claw-stage-")
	if err != nil {
		return err
	}
	defer os.RemoveAll(tmp)
	names, err := extract(data, tag, filepath.Join(tmp, "new"))
	if err != nil {
		return err
	}
	var plan []entry
	for _, name := range names {
		path := filepath.Join(root, name)
		if err = checkParents(root, name); err != nil {
			return err
		}
		present, err := exists(path, false)
		if err != nil {
			return err
		}
		// An older MIDI server can outlive the game and lock these files.
		// Leave identical copies alone. Changed binaries must still be installed.
		if present && (name == "MidiProc.exe" || strings.HasSuffix(name, ".dll")) {
			old, e := os.ReadFile(path)
			if e != nil {
				return e
			}
			next, e := os.ReadFile(filepath.Join(tmp, "new", name))
			if e != nil {
				return e
			}
			if bytes.Equal(old, next) {
				continue
			}
			file, e := os.OpenFile(path, os.O_WRONLY, 0)
			if e != nil {
				return fmt.Errorf("Cannot replace %s. Close the game and MidiProc.exe or restart Windows. %w", name, e)
			}
			file.Close()
		}
		plan = append(plan, entry{name, present})
	}
	journal, err := json.Marshal(plan)
	if err != nil {
		return err
	}
	if err = os.WriteFile(filepath.Join(tmp, "journal.json"), journal, 0600); err != nil {
		return err
	}
	txn := filepath.Join(root, pending)
	prior := filepath.Join(root, backup)
	if ok, e := exists(prior, true); e != nil {
		return e
	} else if ok {
		if _, e = os.Stat(filepath.Join(prior, "journal.json")); e != nil {
			return errors.New("Backup directory is in use.")
		}
		if e = os.RemoveAll(prior); e != nil {
			return e
		}
	}
	if err = os.Rename(tmp, txn); err != nil {
		return err
	}
	for _, e := range plan {
		dest := filepath.Join(root, e.Name)
		if e.Old {
			err = rename(dest, filepath.Join(txn, "old", e.Name))
		}
		if err == nil {
			err = rename(filepath.Join(txn, "new", e.Name), dest)
		}
		if err != nil {
			break
		}
	}
	if err == nil {
		err = os.Rename(txn, prior)
	}
	if err != nil {
		return errors.Join(err, recoverUpdate(root))
	}
	return nil
}

func verify(data []byte, a asset) error {
	sum := sha256.Sum256(data)
	if int64(len(data)) != a.Size || "sha256:"+hex.EncodeToString(sum[:]) != a.Digest {
		return errors.New("GitHub digest mismatch. Original files kept.")
	}
	return nil
}

func update(root string) (string, error) {
	if ok, err := exists(filepath.Join(root, "openclaw-coop.exe"), false); err != nil || !ok {
		if pendingOK, _ := exists(filepath.Join(root, pending), true); !pendingOK {
			return "", errors.New("Place Update.exe beside openclaw-coop.exe.")
		}
	}
	if dirty, e := exists(filepath.Join(root, pending), true); e != nil {
		return "", e
	} else if dirty {
		if e = checkClosed(root); e != nil {
			return "", e
		}
	}
	if err := recoverUpdate(root); err != nil {
		return "", err
	}
	data, err := fetch("?per_page=30", "application/vnd.github+json", 4<<20)
	if err != nil {
		return "", err
	}
	var list []release
	if err = json.Unmarshal(data, &list); err != nil {
		return "", err
	}
	tag, a := latest(list)
	if tag == "" {
		return "No Windows release has been published yet.", nil
	}
	current, err := os.ReadFile(filepath.Join(root, "version.txt"))
	if err != nil && !os.IsNotExist(err) {
		return "", err
	}
	local := strings.TrimSpace(string(current))
	if tagPattern.MatchString(local) && tag <= local {
		return "Already up to date: " + local, nil
	}
	if a.ID <= 0 || a.Size <= 0 || a.Size > maxBytes || !strings.HasPrefix(a.Digest, "sha256:") {
		return "", errors.New("Missing or invalid GitHub release digest.")
	}
	if err = checkClosed(root); err != nil {
		return "", err
	}
	fmt.Printf("Downloading %s (%.1f MB)...\n", tag, float64(a.Size)/1000000)
	archive, err := fetch(fmt.Sprintf("/assets/%d", a.ID), "application/octet-stream", a.Size)
	if err != nil {
		return "", err
	}
	if err = verify(archive, a); err != nil {
		return "", err
	}
	// The player may have started the game during the download.
	if err = checkClosed(root); err != nil {
		return "", err
	}
	fmt.Println("Verified. Installing game files...")
	if err = install(root, archive, tag, move); err != nil {
		return "", err
	}
	return "Installed " + tag + ". Start openclaw-coop.exe to play.", nil
}
