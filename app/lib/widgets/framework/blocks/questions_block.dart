import 'package:flutter/material.dart';
import '../../../models/framework/program_block.dart';
import '../../../models/framework/block_result.dart';
import '../../../models/framework/question.dart';

/// Questions block for collecting user responses during programs
/// Supports multiple question types with validation
class QuestionsBlock extends StatefulWidget implements ProgramBlock {
  final List<Question> questions;
  final Function(QuestionsBlockResult) onComplete;

  // ProgramBlock implementation
  @override
  final String id;
  @override
  final String title;

  const QuestionsBlock({
    super.key,
    required this.id,
    required this.title,
    required this.questions,
    required this.onComplete,
  });

  /// Default implementation - returns the widget itself
  @override
  Widget createWidget(BuildContext context, Function(BlockResult) onComplete) {
    return this;
  }

  @override
  State<QuestionsBlock> createState() => _QuestionsBlockState();
}

/// State class that handles question rendering and response collection
class _QuestionsBlockState extends State<QuestionsBlock> {
  late DateTime _startTime;
  final Map<String, QuestionResponse> _responses = {};
  final Map<String, String> _validationErrors = {};

  @override
  void initState() {
    super.initState();
    _startTime = DateTime.now();
  }

  bool get _allRequiredQuestionsAnswered {
    return widget.questions
        .where((q) => q.required)
        .every((q) => _responses.containsKey(q.id));
  }

  void _updateResponse(Question question, dynamic value) {
    setState(() {
      // Clear any existing validation error
      _validationErrors.remove(question.id);
      
      // Validate the response
      if (question.validate(value)) {
        _responses[question.id] = question.createResponse(value);
      } else {
        // Remove invalid response
        _responses.remove(question.id);
        _validationErrors[question.id] = _getValidationErrorMessage(question, value);
      }
    });
  }

  String _getValidationErrorMessage(Question question, dynamic value) {
    if (question is RatingQuestion) {
      return 'Please select a value between ${question.minValue} and ${question.maxValue}';
    } else if (question is MultipleChoiceQuestion) {
      return 'Please select a valid option';
    } else if (question is TextQuestion) {
      if (value is String) {
        if (value.length < question.minLength) {
          return 'Response must be at least ${question.minLength} characters';
        }
        if (question.maxLength != null && value.length > question.maxLength!) {
          return 'Response must be no more than ${question.maxLength} characters';
        }
      }
      return 'Please provide a valid text response';
    }
    return 'Invalid response';
  }

  void _submitResponses() {
    // Final validation
    bool hasErrors = false;
    setState(() {
      _validationErrors.clear();
      
      for (final question in widget.questions) {
        if (question.required && !_responses.containsKey(question.id)) {
          _validationErrors[question.id] = 'This question is required';
          hasErrors = true;
        }
      }
    });

    if (hasErrors) {
      return;
    }

    final result = QuestionsBlockResult(
      blockId: widget.id,
      startTime: _startTime,
      endTime: DateTime.now(),
      responses: _responses,
      allRequiredResponsesProvided: _allRequiredQuestionsAnswered,
    );

    widget.onComplete(result);
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        title: Text(widget.title),
        automaticallyImplyLeading: false,
      ),
      body: Padding(
        padding: const EdgeInsets.all(16.0),
        child: Column(
          children: [
            Expanded(
              child: ListView.builder(
                itemCount: widget.questions.length,
                itemBuilder: (context, index) {
                  final question = widget.questions[index];
                  return Card(
                    margin: const EdgeInsets.only(bottom: 16),
                    child: Padding(
                      padding: const EdgeInsets.all(16),
                      child: _buildQuestionWidget(question),
                    ),
                  );
                },
              ),
            ),
            const SizedBox(height: 16),
            SizedBox(
              width: double.infinity,
              child: ElevatedButton(
                onPressed: _allRequiredQuestionsAnswered ? _submitResponses : null,
                style: ElevatedButton.styleFrom(
                  padding: const EdgeInsets.symmetric(vertical: 16),
                  backgroundColor: Colors.blue,
                  foregroundColor: Colors.white,
                ),
                child: const Text(
                  'Submit Responses',
                  style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
                ),
              ),
            ),
          ],
        ),
      ),
    );
  }

  Widget _buildQuestionWidget(Question question) {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        // Question text with required indicator
        RichText(
          text: TextSpan(
            style: const TextStyle(fontSize: 16, color: Colors.black87),
            children: [
              TextSpan(text: question.text),
              if (question.required)
                const TextSpan(
                  text: ' *',
                  style: TextStyle(color: Colors.red, fontWeight: FontWeight.bold),
                ),
            ],
          ),
        ),
        const SizedBox(height: 12),
        
        // Question-specific input widget
        _buildInputWidget(question),
        
        // Validation error message
        if (_validationErrors.containsKey(question.id)) ...[
          const SizedBox(height: 8),
          Text(
            _validationErrors[question.id]!,
            style: const TextStyle(color: Colors.red, fontSize: 12),
          ),
        ],
      ],
    );
  }

  Widget _buildInputWidget(Question question) {
    if (question is RatingQuestion) {
      return _buildRatingInput(question);
    } else if (question is MultipleChoiceQuestion) {
      return _buildMultipleChoiceInput(question);
    } else if (question is TextQuestion) {
      return _buildTextInput(question);
    } else if (question is YesNoQuestion) {
      return _buildYesNoInput(question);
    } else if (question is LikertQuestion) {
      return _buildLikertInput(question);
    }
    
    return const Text('Unsupported question type');
  }

  Widget _buildRatingInput(RatingQuestion question) {
    final currentValue = _responses[question.id]?.getValue<int>();
    
    return Column(
      children: [
        // Scale labels
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            Expanded(
              child: Text(
                question.minLabel,
                style: const TextStyle(fontSize: 12, color: Colors.grey),
                textAlign: TextAlign.left,
              ),
            ),
            Expanded(
              child: Text(
                question.maxLabel,
                style: const TextStyle(fontSize: 12, color: Colors.grey),
                textAlign: TextAlign.right,
              ),
            ),
          ],
        ),
        const SizedBox(height: 8),
        
        // Slider
        Slider(
          value: (currentValue ?? question.minValue).toDouble(),
          min: question.minValue.toDouble(),
          max: question.maxValue.toDouble(),
          divisions: question.rangeSize - 1,
          label: currentValue?.toString(),
          onChanged: (value) => _updateResponse(question, value.round()),
        ),
        
        // Current value display
        if (currentValue != null)
          Text(
            'Selected: $currentValue',
            style: const TextStyle(fontWeight: FontWeight.bold),
          ),
      ],
    );
  }

  Widget _buildMultipleChoiceInput(MultipleChoiceQuestion question) {
    if (question.allowMultiple) {
      return _buildMultiSelectInput(question);
    } else {
      return _buildSingleSelectInput(question);
    }
  }

  Widget _buildSingleSelectInput(MultipleChoiceQuestion question) {
    final currentValue = _responses[question.id]?.getValue<String>();

    return RadioGroup<String>(
      groupValue: currentValue,
      onChanged: (value) => _updateResponse(question, value),
      child: Column(
        children: question.options.map((option) {
          return RadioListTile<String>(
            title: Text(option),
            value: option,
            dense: true,
            contentPadding: EdgeInsets.zero,
          );
        }).toList(),
      ),
    );
  }

  Widget _buildMultiSelectInput(MultipleChoiceQuestion question) {
    final currentValues = _responses[question.id]?.getValue<List<String>>() ?? <String>[];
    
    return Column(
      children: question.options.map((option) {
        return CheckboxListTile(
          title: Text(option),
          value: currentValues.contains(option),
          onChanged: (checked) {
            final newValues = List<String>.from(currentValues);
            if (checked == true) {
              newValues.add(option);
            } else {
              newValues.remove(option);
            }
            _updateResponse(question, newValues);
          },
          dense: true,
          contentPadding: EdgeInsets.zero,
        );
      }).toList(),
    );
  }

  Widget _buildTextInput(TextQuestion question) {
    final currentValue = _responses[question.id]?.getValue<String>() ?? '';
    
    return TextFormField(
      initialValue: currentValue,
      maxLines: question.multiline ? null : 1,
      maxLength: question.maxLength,
      decoration: InputDecoration(
        hintText: 'Enter your response...',
        border: const OutlineInputBorder(),
        helperText: question.minLength > 0 
            ? 'Minimum ${question.minLength} characters'
            : null,
      ),
      onChanged: (value) => _updateResponse(question, value),
    );
  }

  Widget _buildYesNoInput(YesNoQuestion question) {
    final currentValue = _responses[question.id]?.getValue<String>();

    return RadioGroup<String>(
      groupValue: currentValue,
      onChanged: (value) => _updateResponse(question, value),
      child: Row(
        children: [
          Expanded(
            child: RadioListTile<String>(
              title: const Text('Yes'),
              value: 'Yes',
              dense: true,
              contentPadding: EdgeInsets.zero,
            ),
          ),
          Expanded(
            child: RadioListTile<String>(
              title: const Text('No'),
              value: 'No',
              dense: true,
              contentPadding: EdgeInsets.zero,
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildLikertInput(LikertQuestion question) {
    final currentValue = _responses[question.id]?.getValue<int>();

    final labels = [
      'Strongly Disagree',
      'Disagree',
      'Neutral',
      'Agree',
      'Strongly Agree'
    ];

    return RadioGroup<int>(
      groupValue: currentValue,
      onChanged: (value) => _updateResponse(question, value),
      child: Column(
        children: [
          for (int i = 1; i <= 5; i++)
            RadioListTile<int>(
              title: Text('$i - ${labels[i - 1]}'),
              value: i,
              dense: true,
              contentPadding: EdgeInsets.zero,
            ),
        ],
      ),
    );
  }
}