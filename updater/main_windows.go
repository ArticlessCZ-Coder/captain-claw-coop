package main

import (
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"syscall"
)

// One OS-owned lock per installation. A terminated process releases it too.
func run(root string) (string, error) {
	path, e := syscall.UTF16PtrFromString(filepath.Join(root, ".claw-update.lock"))
	if e != nil {
		return "", e
	}
	lock, e := syscall.CreateFile(path, syscall.GENERIC_WRITE, 0, nil, syscall.OPEN_ALWAYS, syscall.FILE_ATTRIBUTE_NORMAL, 0)
	if e != nil {
		return "", errors.New("An update is running or this directory is not writable.")
	}
	defer syscall.CloseHandle(lock)
	if _, err := os.Stat(filepath.Join(root, "..", ".git")); err == nil {
		return "", errors.New("This is a development checkout. Use a separate extracted game folder.")
	}
	return update(root)
}

// An up-to-date installation needs no file access beyond reading its version.
// Check executable locks only when an install or recovery will actually write.
func checkClosed(root string) error {
	for _, name := range []string{"openclaw-coop.exe", "claw-link.exe"} {
		f, err := os.OpenFile(filepath.Join(root, name), os.O_WRONLY, 0)
		if os.IsNotExist(err) {
			continue
		}
		if err != nil {
			return fmt.Errorf("Close %s before updating. Windows reported: %w", name, err)
		}
		f.Close()
	}
	return nil
}

func main() {
	exe, err := os.Executable()
	result := ""
	fmt.Println("Captain Claw Co-op | Checking GitHub Releases...")
	if err == nil {
		result, err = run(filepath.Dir(exe))
	}
	if err != nil {
		fmt.Println("Update failed:", err)
	} else {
		fmt.Println(result)
	}
	if len(os.Args) < 2 || os.Args[1] != "--no-prompt" {
		fmt.Println("Press Enter to close.")
		fmt.Scanln()
	}
	if err != nil {
		os.Exit(1)
	}
}
