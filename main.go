package main

/*
#cgo LDFLAGS: -lm
#include "c/processor.h"
#include <stdlib.h>
*/
import "C"
import (
	"flag"
	"fmt"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"unsafe"
)

type Result struct {
	Index    int
	Filename string
	Success  bool
}

func findImageFiles(dirpath string) ([]string, error) {
	files, err := os.ReadDir(dirpath)
	if err != nil {
		return nil, err
	}

	var imageFiles []string
	for _, file := range files {
		if !file.IsDir() && strings.HasSuffix(strings.ToLower(file.Name()), ".jpg") {
			imageFiles = append(imageFiles, file.Name())
		}
	}

	return imageFiles, nil
}

func processImage(inputPath, outputPath string) bool {
	inputPathC := C.CString(inputPath)
	outputPathC := C.CString(outputPath)
	defer C.free(unsafe.Pointer(inputPathC))
	defer C.free(unsafe.Pointer(outputPathC))

	result := C.process_image(inputPathC, outputPathC)
	return result == 0
}

func processAllImages(inputDir, outputDir string, imageFiles []string) (int, int) {
	totalImages := len(imageFiles)
	results := make(chan Result, totalImages)

	var wg sync.WaitGroup
	for i, filename := range imageFiles {
		defer wg.Add(1)
		go func(index int, name string) {
			inputPath := filepath.Join(inputDir, name)
			outputPath := filepath.Join(outputDir, name)

			sucess := processImage(inputPath, outputPath)
			results <- Result{Index: index, Filename: name, Success: sucess}
		}(i, filename)

	}

	go func() {
		wg.Wait()
		close(results)
	}()

	successCount := 0
	failCount := 0

	for result := range results {
		fmt.Printf("[%d/%d] Processing....%s", result.Index+1, totalImages, result.Filename)
		if result.Success {
			fmt.Println("✓")
			successCount++
		} else {
			fmt.Println("x")
			failCount++
		}
	}
	return successCount, failCount
}

func main() {
	inputDir := flag.String("input", "", "Input directory with images")
	outputDir := flag.String("output", "", "Output directory for processed images")

	flag.Parse()
	err := os.MkdirAll(*outputDir, 0755)
	if err != nil {
		fmt.Printf("Error creating output directory: %v\n", err)
		os.Exit(1)
	}
	if *inputDir == "" || *outputDir == "" {
		fmt.Println("Usage: image-processor --input <dir> --output <dir>")
		os.Exit(1)
	}

	fmt.Printf("input: %s\n", *inputDir)
	fmt.Printf("output: %s\n", *outputDir)

	imagesFiles, err := findImageFiles(*inputDir)
	if err != nil {
		fmt.Printf("Error reading directory: %v\n", err)
		os.Exit(1)
	}

	if len(imagesFiles) == 0 {
		fmt.Println("No .jpg files found")
		return
	}

	fmt.Printf("Found %d images to process....\n\n", len(imagesFiles))

	sucessCount, failCount := processAllImages(*inputDir, *outputDir, imagesFiles)

	fmt.Printf("\nDone! Processed %d images (%d successful, %d failed)\n",
		len(imagesFiles), sucessCount, failCount)

}
