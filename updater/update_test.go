package main

import (
	"archive/zip"
	"bytes"
	"crypto/sha256"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"os"
	"path/filepath"
	"strings"
	"testing"
)

const tag = "v2026.12.20.002"

func fixture(t *testing.T, version string) []byte {
	var buf bytes.Buffer
	z := zip.NewWriter(&buf)
	write := func(name, content string) {
		w, e := z.Create(name)
		if e != nil {
			t.Fatal(e)
		}
		fmt.Fprint(w, content)
	}
	for _, name := range shipped {
		value := "new"
		if name == "version.txt" {
			value = version
		}
		write(name, value)
	}
	for i := 0; i < 102; i++ {
		write(fmt.Sprintf("scarlet-frames/%d.png", i), "new")
	}
	for _, n := range []string{"SAVES.XML", "COOP-SAVES.XML", "CLAW.REZ", "config.xml", "Update.exe", "extra.txt"} {
		write(n, "ignore")
	}
	if e := z.Close(); e != nil {
		t.Fatal(e)
	}
	return buf.Bytes()
}
func setup(t *testing.T) string {
	root := t.TempDir()
	for _, n := range []string{"openclaw-coop.exe", "MENU.xml", "SAVES.XML", "COOP-SAVES.XML", "CLAW.REZ", "config.xml", "Update.exe", "extra.txt"} {
		if err := os.WriteFile(filepath.Join(root, n), []byte("original"), 0600); err != nil {
			t.Fatal(err)
		}
	}
	return root
}
func check(t *testing.T, root, name, expected string) {
	t.Helper()
	b, err := os.ReadFile(filepath.Join(root, name))
	if err != nil || string(b) != expected {
		t.Fatalf("bad %s: %v", name, err)
	}
}

func TestInstallAndRecovery(t *testing.T) {
	b := fixture(t, tag)
	for _, mode := range []string{"install", "write failure", "interrupted"} {
		t.Run(mode, func(t *testing.T) {
			root := setup(t)
			inject := func(a, b string) error {
				if mode != "install" && strings.HasSuffix(a, filepath.Join("new", "openclaw-coop.exe")) {
					if mode == "interrupted" {
						panic("power loss")
					}
					return errors.New("write failure")
				}
				return move(a, b)
			}
			var err error
			func() {
				defer func() {
					if v := recover(); v != nil && v != "power loss" {
						panic(v)
					}
				}()
				err = install(root, b, tag, inject)
			}()
			if mode == "install" {
				if err != nil {
					t.Fatal(err)
				}
				check(t, root, "openclaw-coop.exe", "new")
				check(t, root, "version.txt", tag)
				check(t, root, filepath.Join(backup, "old", "MENU.xml"), "original")
			} else {
				if mode == "write failure" && err == nil {
					t.Fatal("expected write failure")
				}
				if err = recoverUpdate(root); err != nil {
					t.Fatal(err)
				}
				check(t, root, "openclaw-coop.exe", "original")
				check(t, root, "MENU.xml", "original")
				if _, e := os.Stat(filepath.Join(root, "ASSETS.ZIP")); !os.IsNotExist(e) {
					t.Fatal("partial install")
				}
			}
			for _, n := range []string{"SAVES.XML", "COOP-SAVES.XML", "CLAW.REZ", "config.xml", "Update.exe", "extra.txt"} {
				check(t, root, n, "original")
			}
		})
	}
}
func TestReleaseSelection(t *testing.T) {
	a := asset{Name: assetName}
	got, _ := latest([]release{{"v2030.01.01.001", true, []asset{a}}, {tag, false, []asset{a}}, {"v2026.12.20.001", false, []asset{a}}, {"other", false, []asset{a}}})
	if got != tag {
		t.Fatal(got)
	}
	if verify([]byte("changed"), a) == nil {
		t.Fatal("bad digest accepted")
	}
	if install(setup(t), fixture(t, "other"), tag, move) == nil {
		t.Fatal("wrong version")
	}
}

// The packager must produce an archive that this updater can consume.
func TestRealPackage(t *testing.T) {
	path := os.Getenv("CLAW_PACKAGE")
	if path == "" {
		t.Skip("run tools/package_windows.py")
	}
	data, e := os.ReadFile(path)
	if e != nil {
		t.Fatal(e)
	}
	root := setup(t)
	version := os.Getenv("CLAW_TAG")
	if e = install(root, data, version, move); e != nil {
		t.Fatal(e)
	}
	check(t, root, "version.txt", version+"\n")
	for _, name := range []string{"SAVES.XML", "COOP-SAVES.XML", "CLAW.REZ", "config.xml", "Update.exe"} {
		check(t, root, name, "original")
	}
}

// Serve the same API shape as GitHub without uploading a release.
type fake func(*http.Request) (*http.Response, error)

func (f fake) RoundTrip(req *http.Request) (*http.Response, error) { return f(req) }
func TestOneClick(t *testing.T) {
	b := fixture(t, tag)
	root := setup(t)
	count := 0
	prev := client.Transport
	defer func() { client.Transport = prev }()
	client.Transport = fake(func(req *http.Request) (*http.Response, error) {
		if req.URL.Host != "api.github.com" {
			t.Fatal("wrong service")
		}
		data := b
		if strings.HasSuffix(req.URL.Path, "/releases") {
			a := asset{ID: 42, Name: assetName, Size: int64(len(b)), Digest: fmt.Sprintf("sha256:%x", sha256.Sum256(b))}
			data, _ = json.Marshal([]release{{tag, false, []asset{a}}})
		} else {
			count++
		}
		return &http.Response{StatusCode: 200, Body: io.NopCloser(bytes.NewReader(data)), Header: make(http.Header)}, nil
	})
	for i := 0; i < 2; i++ {
		if _, e := run(root); e != nil {
			t.Fatal(e)
		}
	}
	if count != 1 {
		t.Fatal("unexpected repeat download")
	}
	check(t, root, "version.txt", tag)
}
